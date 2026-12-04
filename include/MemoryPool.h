
#pragma once

#include <cstddef>

class MemoryPool
{
    private:
        void* memory;
        std::size_t poolSize;
        std::size_t peakUsedMemory;
        
        struct alignas(std::max_align_t) FreeBlock
        {
            std::size_t size;
            FreeBlock* next;
            bool isFree;
            std::size_t requestedSize;
        };

        FreeBlock* freeList = nullptr;
    public:
        explicit MemoryPool(std::size_t size);
        ~MemoryPool();

        MemoryPool(const MemoryPool&) = delete;
        MemoryPool& operator=(const MemoryPool&) = delete;
        std::size_t getFreeMemory() const;
        std::size_t getLargestFreeBlock() const;
        std::size_t getFreeBlockCount() const;
        std::size_t getUsedMemory() const;
        std::size_t getMetadataOverhead() const;
        std::size_t getAllocationCount() const;
        std::size_t getPeakUsedMemory() const;

        double getFragmentation() const;

        void calculateMemoryUsage(std::size_t& usedMemory, std::size_t& metadataOverhead) const;
        void* allocate(std::size_t size);
        void deallocate(void* ptr);
        void* reallocate(void* ptr, std::size_t newSize);
};
