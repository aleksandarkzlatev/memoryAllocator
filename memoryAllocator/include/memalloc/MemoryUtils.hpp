#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <limits>

namespace memalloc {

    inline constexpr std::size_t kBaseAlignment = alignof(std::max_align_t);

    inline constexpr std::uint32_t kDirectUserTag = 0xD1EC7A11u;
    inline constexpr std::uint32_t kOverAlignedUserTag = 0xA116ED7Au;
    inline constexpr std::size_t kAlignPrefixSize = sizeof(std::size_t) + sizeof(std::uint32_t);

    [[nodiscard]] constexpr bool isPowerOfTwo(std::size_t value) noexcept {
        return std::has_single_bit(value);
    }

    [[nodiscard]] inline bool checkedAdd(std::size_t a,
        std::size_t b,
        std::size_t& out) noexcept {
        if (a > std::numeric_limits<std::size_t>::max() - b) {
            return false;
        }
        out = a + b;
        return true;
    }

    [[nodiscard]] inline bool checkedAlignUp(std::size_t value,
        std::size_t alignment,
        std::size_t& out) noexcept {
        if (!isPowerOfTwo(alignment)) {
            return false;
        }
        const std::size_t mask = alignment - 1;
        if (!checkedAdd(value, mask, out)) {
            return false;
        }
        out &= ~mask;
        return true;
    }

    [[nodiscard]] constexpr std::size_t alignUpConstexpr(std::size_t value,
        std::size_t alignment) noexcept {
        return (value + (alignment - 1)) & ~(alignment - 1);
    }

    [[nodiscard]] inline bool checkedAlignUpAddr(std::uintptr_t addr,
        std::size_t alignment,
        std::uintptr_t& out) noexcept {
        if (!isPowerOfTwo(alignment)) {
            return false;
        }
        const std::uintptr_t mask = static_cast<std::uintptr_t>(alignment - 1);
        if (addr > std::numeric_limits<std::uintptr_t>::max() - mask) {
            return false;
        }
        out = (addr + mask) & ~mask;
        return true;
    }

    [[nodiscard]] inline bool checkedNextPowerOfTwo(std::size_t value,
        std::size_t& out) noexcept {
        if (value == 0) {
            out = 1;
            return true;
        }
        constexpr std::size_t kMaxPow2 =
            std::size_t{ 1 } << (std::numeric_limits<std::size_t>::digits - 1);
        if (value > kMaxPow2) {
            return false;
        }
        out = std::bit_ceil(value);
        return true;
    }

    [[nodiscard]] inline std::size_t floorPowerOfTwo(std::size_t value) noexcept {
        return std::bit_floor(value);
    }

    [[nodiscard]] inline unsigned int log2Pow2(std::size_t value) noexcept {
        return static_cast<unsigned int>(std::countr_zero(value));
    }

    [[nodiscard]] inline bool isAlignedAddr(std::uintptr_t addr,
        std::size_t alignment) noexcept {
        return isPowerOfTwo(alignment) &&
            (addr & static_cast<std::uintptr_t>(alignment - 1)) == 0;
    }

    [[nodiscard]] inline std::uintptr_t toAddr(const void* ptr) noexcept {
        return reinterpret_cast<std::uintptr_t>(ptr);
    }

    [[nodiscard]] inline std::byte* alignUpPtr(std::byte* ptr,
        std::size_t alignment) noexcept {
        if (ptr == nullptr) {
            return nullptr;
        }
        const std::uintptr_t addr = toAddr(ptr);
        std::uintptr_t aligned = 0;
        if (!checkedAlignUpAddr(addr, alignment, aligned)) {
            return nullptr;
        }
        return ptr + (aligned - addr);
    }

    inline void writeUserPrefix(std::byte* blockStart,
        std::byte* userPtr, 
        bool overAligned) noexcept {
        if (overAligned) {
            const std::size_t backOffset = static_cast<std::size_t>(userPtr - blockStart);
            std::memcpy(userPtr - sizeof(std::uint32_t) - sizeof(std::size_t),
                &backOffset, sizeof(std::size_t));
            const std::uint32_t tag = kOverAlignedUserTag;
            std::memcpy(userPtr - sizeof(std::uint32_t), &tag, sizeof(std::uint32_t));
        }
        else {
            const std::uint32_t tag = kDirectUserTag;
            std::memcpy(userPtr - sizeof(std::uint32_t), &tag, sizeof(std::uint32_t));
        }
    }

    [[nodiscard]] inline bool resolveBlockStart(std::byte* userPtr,
        std::byte* dataStart,
        std::size_t directHeaderOffset,
        std::size_t overAlignedMinOffset,
        std::byte*& outBlockStart,
        std::size_t& outUserOffset,
        bool& outOverAligned) noexcept {
        const std::size_t dist = static_cast<std::size_t>(userPtr - dataStart);
        if (dist < directHeaderOffset) {
            return false;
        }

        std::uint32_t tag = 0;
        std::memcpy(&tag, userPtr - sizeof(std::uint32_t), sizeof(std::uint32_t));

        if (tag == kDirectUserTag) {
            outBlockStart = userPtr - directHeaderOffset;
            outUserOffset = directHeaderOffset;
            outOverAligned = false;
            return true;
        }

        if (tag == kOverAlignedUserTag) {
            if (dist < overAlignedMinOffset) {
                return false;
            }
            std::size_t backOffset = 0;
            std::memcpy(&backOffset,
                userPtr - sizeof(std::uint32_t) - sizeof(std::size_t),
                sizeof(std::size_t));
            if (backOffset < overAlignedMinOffset || backOffset > dist) {
                return false;
            }
            outBlockStart = userPtr - backOffset;
            outUserOffset = backOffset;
            outOverAligned = true;
            return isAlignedAddr(toAddr(outBlockStart), kBaseAlignment);
        }

        return false;
    }

    [[nodiscard]] inline bool verifyUserPrefix(const std::byte* blockStart,
        const std::byte* userPtr,
        bool overAligned) noexcept {
        std::uint32_t tag = 0;
        std::memcpy(&tag, userPtr - sizeof(std::uint32_t), sizeof(std::uint32_t));
        if (overAligned) {
            if (tag != kOverAlignedUserTag) {
                return false;
            }
            std::size_t backOffset = 0;
            std::memcpy(&backOffset,
                userPtr - sizeof(std::uint32_t) - sizeof(std::size_t),
                sizeof(std::size_t));
            return backOffset == static_cast<std::size_t>(userPtr - blockStart);
        }
        return tag == kDirectUserTag;
    }

}