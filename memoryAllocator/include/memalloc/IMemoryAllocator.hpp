#pragma once

#include <cstddef>

namespace memalloc {

    enum class FreeStatus {
        Ok,
        NullPtr,          
        OutOfBounds,       
        Misaligned,        
        InvalidBlock,      
        DoubleFree,        
        CorruptedMetadata  
    };

    constexpr const char* toString(FreeStatus status) noexcept {
        switch (status) {
        case FreeStatus::Ok:                return "Ok";
        case FreeStatus::NullPtr:           return "NullPtr (no-op)";
        case FreeStatus::OutOfBounds:       return "OutOfBounds";
        case FreeStatus::Misaligned:        return "Misaligned";
        case FreeStatus::InvalidBlock:      return "InvalidBlock";
        case FreeStatus::DoubleFree:        return "DoubleFree";
        case FreeStatus::CorruptedMetadata: return "CorruptedMetadata";
        }
        return "Unknown";
    }

    struct AllocatorStats {
        std::size_t capacity = 0;
        std::size_t usedBytes = 0;
        std::size_t freeBytes = 0;
        std::size_t largestFreeBlock = 0;
        std::size_t internalWasteBytes = 0;
        std::size_t metadataOverheadBytes = 0;
        std::size_t activeAllocations = 0;
    };

    class IMemoryAllocator {
    public:
        IMemoryAllocator() = default;
        IMemoryAllocator(const IMemoryAllocator&) = delete;
        IMemoryAllocator& operator=(const IMemoryAllocator&) = delete;
        IMemoryAllocator(IMemoryAllocator&&) = delete;
        IMemoryAllocator& operator=(IMemoryAllocator&&) = delete;
        virtual ~IMemoryAllocator() = default;

       
        [[nodiscard]] virtual void* alloc(
            std::size_t size,
            std::size_t alignment = alignof(std::max_align_t)) noexcept = 0;

        virtual FreeStatus free(void* ptr) noexcept = 0;

        [[nodiscard]] virtual const char* name() const noexcept = 0;
        [[nodiscard]] virtual std::size_t capacity() const noexcept = 0;
        [[nodiscard]] virtual std::size_t usedBytes() const noexcept = 0;
        [[nodiscard]] virtual std::size_t freeBytes() const noexcept = 0;

      
        [[nodiscard]] virtual std::size_t largestFreeBlock() const noexcept = 0;

        [[nodiscard]] virtual std::size_t internalWasteBytes() const noexcept = 0;

        [[nodiscard]] virtual std::size_t metadataOverheadBytes() const noexcept = 0;

        [[nodiscard]] virtual std::size_t activeAllocations() const noexcept = 0;
        [[nodiscard]] virtual bool validateHeap() const noexcept = 0;

        [[nodiscard]] AllocatorStats stats() const noexcept {
            return AllocatorStats{
                capacity(),
                usedBytes(),
                freeBytes(),
                largestFreeBlock(),
                internalWasteBytes(),
                metadataOverheadBytes(),
                activeAllocations()
            };
        }
    };

}