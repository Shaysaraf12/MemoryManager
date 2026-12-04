
#pragma once

#include <cstddef>

class MemoryPool
{
    private:
        void* memory;
        std::size_t poolSize;
        
        struct alignas(std::max_align_t) FreeBlock
        {
            std::size_t size;
            FreeBlock* next;
            bool isFree;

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
        double getFragmentation() const;

        void* allocate(std::size_t size);
        void deallocate(void* ptr);

};
