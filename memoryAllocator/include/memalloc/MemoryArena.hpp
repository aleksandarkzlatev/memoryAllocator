#pragma once

#include "MemoryUtils.hpp"

#include <cstddef>

namespace memalloc {

    class MemoryArena {
    private:
        void release() noexcept;

        std::byte* buffer_ = nullptr;
        std::size_t size_ = 0;
        std::size_t alignment_ = kBaseAlignment;
    public:
        explicit MemoryArena(std::size_t size,
            std::size_t alignment = kBaseAlignment);
        ~MemoryArena() noexcept;

        MemoryArena(const MemoryArena&) = delete;
        MemoryArena& operator=(const MemoryArena&) = delete;

        MemoryArena(MemoryArena&& other) noexcept;
        MemoryArena& operator=(MemoryArena&& other) noexcept;

        [[nodiscard]] std::byte* data() noexcept { return buffer_; }
        [[nodiscard]] const std::byte* data() const noexcept { return buffer_; }
        [[nodiscard]] std::size_t size() const noexcept { return size_; }
        [[nodiscard]] std::size_t alignment() const noexcept { return alignment_; }

    
    };

}