#include "../include/memalloc/MemoryArena.hpp"

#include <algorithm>
#include <new>
#include <stdexcept>
#include <utility>

namespace memalloc {
    
    MemoryArena::MemoryArena(std::size_t size, std::size_t alignment) {
        if (size == 0) {
            throw std::invalid_argument("MemoryArena size must be greater than 0");
        }
        if (!isPowerOfTwo(alignment)) {
            throw std::invalid_argument("MemoryArena alignment must be a power of two");
        }

        alignment_ = std::max(alignment, kBaseAlignment);
        buffer_ = static_cast<std::byte*>(
            ::operator new(size, std::align_val_t{ alignment_ }));
        size_ = size;
    }

    MemoryArena::~MemoryArena() noexcept {
        release();
    }

    MemoryArena::MemoryArena(MemoryArena&& other) noexcept
        : buffer_(std::exchange(other.buffer_, nullptr)),
        size_(std::exchange(other.size_, 0)),
        alignment_(std::exchange(other.alignment_, kBaseAlignment)) {
    }

    MemoryArena& MemoryArena::operator=(MemoryArena&& other) noexcept {
        if (this != &other) {
            release();
            buffer_ = std::exchange(other.buffer_, nullptr);
            size_ = std::exchange(other.size_, 0);
            alignment_ = std::exchange(other.alignment_, kBaseAlignment);
        }
        return *this;
    }

    void MemoryArena::release() noexcept {
        if (buffer_ != nullptr) {
            ::operator delete(buffer_, std::align_val_t{ alignment_ });
            buffer_ = nullptr;
            size_ = 0;
        }
    }

} 