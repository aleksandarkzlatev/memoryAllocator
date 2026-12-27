#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <functional>
#include <utility>

namespace memalloc {

    struct IntrusiveAvlNode {
        IntrusiveAvlNode* left = nullptr;
        IntrusiveAvlNode* right = nullptr;
        IntrusiveAvlNode* parent = nullptr;
        int height = 1;
    };

   
    template <typename Key, typename KeyExtractor, typename Compare = std::less<Key>>
    class IntrusiveAvlTree {
    public:
        explicit IntrusiveAvlTree(KeyExtractor extractor = KeyExtractor{},
            Compare compare = Compare{}) noexcept
            : keyExtractor_(std::move(extractor)), compare_(std::move(compare)) {
        }

        IntrusiveAvlTree(const IntrusiveAvlTree&) = delete;
        IntrusiveAvlTree& operator=(const IntrusiveAvlTree&) = delete;

        [[nodiscard]] bool empty() const noexcept { return root_ == nullptr; }
        [[nodiscard]] std::size_t size() const noexcept { return size_; }

        void clear() noexcept {
            root_ = nullptr;
            size_ = 0;
        }

        bool insert(IntrusiveAvlNode* node) noexcept {
            if (node == nullptr) {
                return false;
            }
            node->left = nullptr;
            node->right = nullptr;
            node->parent = nullptr;
            node->height = 1;

            if (root_ == nullptr) {
                root_ = node;
                size_ = 1;
                return true;
            }

            const Key key = keyExtractor_(node);
            IntrusiveAvlNode* cur = root_;
            IntrusiveAvlNode* parent = nullptr;
            bool goLeft = false;

            while (cur != nullptr) {
                parent = cur;
                const Key curKey = keyExtractor_(cur);
                if (compare_(key, curKey)) {
                    cur = cur->left;
                    goLeft = true;
                }
                else if (compare_(curKey, key)) {
                    cur = cur->right;
                    goLeft = false;
                }
                else {
                    return false;
                }
            }

            node->parent = parent;
            if (goLeft) {
                parent->left = node;
            }
            else {
                parent->right = node;
            }

            ++size_;
            rebalanceUp(parent);
            return true;
        }

        void erase(IntrusiveAvlNode* target) noexcept {
            if (target == nullptr) {
                return;
            }

            IntrusiveAvlNode* rebalanceStart = nullptr;

            if (target->left == nullptr || target->right == nullptr) {
                IntrusiveAvlNode* child =
                    (target->left != nullptr) ? target->left : target->right;
                IntrusiveAvlNode* parent = target->parent;

                replaceChild(parent, target, child);
                if (child != nullptr) {
                    child->parent = parent;
                }
                rebalanceStart = parent;
            }
            else {
                IntrusiveAvlNode* succ = minNodeFrom(target->right);

                if (succ == target->right) {
                    succ->left = target->left;
                    target->left->parent = succ;
                    succ->parent = target->parent;
                    replaceChild(target->parent, target, succ);
                    rebalanceStart = succ;
                }
                else {
                    IntrusiveAvlNode* succParent = succ->parent;
                    IntrusiveAvlNode* succRight = succ->right;

                    succParent->left = succRight;
                    if (succRight != nullptr) {
                        succRight->parent = succParent;
                    }

                    succ->left = target->left;
                    target->left->parent = succ;
                    succ->right = target->right;
                    target->right->parent = succ;

                    succ->parent = target->parent;
                    replaceChild(target->parent, target, succ);
                    rebalanceStart = succParent;
                }
            }

            target->left = nullptr;
            target->right = nullptr;
            target->parent = nullptr;
            target->height = 1;

            --size_;
            rebalanceUp(rebalanceStart);
        }

        [[nodiscard]] IntrusiveAvlNode* lowerBound(const Key& targetKey) const noexcept {
            IntrusiveAvlNode* cur = root_;
            IntrusiveAvlNode* best = nullptr;
            while (cur != nullptr) {
                if (!compare_(keyExtractor_(cur), targetKey)) {
                    best = cur;
                    cur = cur->left;
                }
                else {
                    cur = cur->right;
                }
            }
            return best;
        }

        [[nodiscard]] IntrusiveAvlNode* maxNode() const noexcept {
            IntrusiveAvlNode* cur = root_;
            if (cur == nullptr) {
                return nullptr;
            }
            while (cur->right != nullptr) {
                cur = cur->right;
            }
            return cur;
        }

        template <typename NodeValidator>
        [[nodiscard]] bool validate(NodeValidator&& nodeValidator) const noexcept {
            std::size_t visited = 0;
            int computedHeight = 0;
            const bool ok = validateSubtree(root_, nullptr, false, Key{}, false, Key{},
                0, visited, computedHeight, nodeValidator);
            return ok && visited == size_;
        }

        [[nodiscard]] bool validate() const noexcept {
            return validate([](const IntrusiveAvlNode*) noexcept { return true; });
        }

    private:
        static constexpr int kMaxValidDepth = 128;

        static int nodeHeight(const IntrusiveAvlNode* node) noexcept {
            return (node != nullptr) ? node->height : 0;
        }

        static void updateHeight(IntrusiveAvlNode* node) noexcept {
            node->height = 1 + std::max(nodeHeight(node->left), nodeHeight(node->right));
        }

        static int balanceFactor(const IntrusiveAvlNode* node) noexcept {
            return (node != nullptr)
                ? (nodeHeight(node->left) - nodeHeight(node->right))
                : 0;
        }

        static IntrusiveAvlNode* minNodeFrom(IntrusiveAvlNode* node) noexcept {
            while (node->left != nullptr) {
                node = node->left;
            }
            return node;
        }

        void replaceChild(IntrusiveAvlNode* parent,
            IntrusiveAvlNode* oldChild,
            IntrusiveAvlNode* newChild) noexcept {
            if (parent == nullptr) {
                root_ = newChild;
            }
            else if (parent->left == oldChild) {
                parent->left = newChild;
            }
            else {
                parent->right = newChild;
            }
        }

        IntrusiveAvlNode* rotateRight(IntrusiveAvlNode* y) noexcept {
            IntrusiveAvlNode* x = y->left;
            IntrusiveAvlNode* t2 = x->right;

            x->right = y;
            y->left = t2;
            if (t2 != nullptr) {
                t2->parent = y;
            }

            IntrusiveAvlNode* yParent = y->parent;
            x->parent = yParent;
            y->parent = x;
            replaceChild(yParent, y, x);

            updateHeight(y);
            updateHeight(x);
            return x;
        }

        IntrusiveAvlNode* rotateLeft(IntrusiveAvlNode* x) noexcept {
            IntrusiveAvlNode* y = x->right;
            IntrusiveAvlNode* t2 = y->left;

            y->left = x;
            x->right = t2;
            if (t2 != nullptr) {
                t2->parent = x;
            }

            IntrusiveAvlNode* xParent = x->parent;
            y->parent = xParent;
            x->parent = y;
            replaceChild(xParent, x, y);

            updateHeight(x);
            updateHeight(y);
            return y;
        }

        void rebalanceUp(IntrusiveAvlNode* node) noexcept {
            while (node != nullptr) {
                updateHeight(node);
                const int bf = balanceFactor(node);
                if (bf > 1) {
                    if (balanceFactor(node->left) < 0) {
                        rotateLeft(node->left);
                    }
                    node = rotateRight(node);
                }
                else if (bf < -1) {
                    if (balanceFactor(node->right) > 0) {
                        rotateRight(node->right);
                    }
                    node = rotateLeft(node);
                }
                node = node->parent;
            }
        }

        template <typename NodeValidator>
        bool validateSubtree(const IntrusiveAvlNode* node,
            const IntrusiveAvlNode* expectedParent,
            bool hasMin,
            const Key& minKey,
            bool hasMax,
            const Key& maxKey,
            int depth,
            std::size_t& visited,
            int& outHeight,
            NodeValidator& nodeValidator) const noexcept {
            if (node == nullptr) {
                outHeight = 0;
                return true;
            }
            if (depth > kMaxValidDepth) {
                return false;
            }
            if (!nodeValidator(node)) {
                return false;
            }
            if (node->parent != expectedParent) {
                return false;
            }

            const Key curKey = keyExtractor_(node);
            if (hasMin && !compare_(minKey, curKey)) {
                return false;
            }
            if (hasMax && !compare_(curKey, maxKey)) {
                return false;
            }

            int leftHeight = 0;
            if (!validateSubtree(node->left, node, hasMin, minKey, true, curKey,
                depth + 1, visited, leftHeight, nodeValidator)) {
                return false;
            }

            int rightHeight = 0;
            if (!validateSubtree(node->right, node, true, curKey, hasMax, maxKey,
                depth + 1, visited, rightHeight, nodeValidator)) {
                return false;
            }

            if (std::abs(leftHeight - rightHeight) > 1) {
                return false;
            }

            outHeight = 1 + std::max(leftHeight, rightHeight);
            if (node->height != outHeight) {
                return false;
            }

            ++visited;
            return true;
        }

        IntrusiveAvlNode* root_ = nullptr;
        std::size_t size_ = 0;
        KeyExtractor keyExtractor_{};
        Compare compare_{};
    };

}