
#include "MemoryPool.h"
#include <new>
#include <cstdint>


MemoryPool::MemoryPool(std::size_t size)
    : poolSize(size)
{
    memory = ::operator new(size);
    freeList = new (memory) FreeBlock;   
    freeList->size = size - sizeof(FreeBlock);    
    freeList->next = nullptr;
    freeList->isFree = true;

}

void* MemoryPool::allocate(std::size_t size)
{
    if (size == 0)
        return nullptr;

    constexpr std::size_t alignment = alignof(std::max_align_t);

    std::size_t remainder = size % alignment;

    if (remainder != 0)
        size += alignment - remainder;

    FreeBlock* current = freeList;
    FreeBlock* previous = nullptr;

    while (current != nullptr)
    {
        if (current->size >= size)
        {
            void* allocatedMemory =
                reinterpret_cast<char*>(current) + sizeof(FreeBlock);

            current->isFree = false;

            if (current->size - size >= sizeof(FreeBlock) + alignment)
            {
                std::size_t originalSize = current->size;

                FreeBlock* newBlock = new (
                    reinterpret_cast<char*>(current)
                    + sizeof(FreeBlock) + size
                ) FreeBlock;

                newBlock->size =
                    originalSize - size - sizeof(FreeBlock);

                newBlock->next = current->next;
                newBlock->isFree = true;

                current->size = size;

                if (previous == nullptr)
                    freeList = newBlock;
                else
                    previous->next = newBlock;
            }
            else
            {
                if (previous == nullptr)
                    freeList = current->next;
                else
                    previous->next = current->next;
            }

            return allocatedMemory;
        }

        previous = current;
        current = current->next;
    }

    return nullptr;
}



void MemoryPool::deallocate(void* ptr)
{
    if (ptr == nullptr)
        return;

    std::uintptr_t start = reinterpret_cast<std::uintptr_t>(memory);
    std::uintptr_t end = start + poolSize;
    std::uintptr_t address = reinterpret_cast<std::uintptr_t>(ptr);

    if (address < start || address >= end)
        return;

    FreeBlock* block = reinterpret_cast<FreeBlock*>(
        static_cast<char*>(ptr) - sizeof(FreeBlock)
    );

    FreeBlock* current = freeList;
    FreeBlock* previous = nullptr;

    // Find the correct position by memory address
    while (current != nullptr &&
           reinterpret_cast<std::uintptr_t>(current) <
           reinterpret_cast<std::uintptr_t>(block))
    {
        previous = current;
        current = current->next;
    }

    // Prevent double free
    if (current == block)
        return;

    // Insert the block into the free list
    block->next = current;

    if (previous == nullptr)
        freeList = block;
    else
        previous->next = block;

    // Merge with the next block
    if (current != nullptr)
    {
        char* blockEnd = reinterpret_cast<char*>(block)
                       + sizeof(FreeBlock) + block->size;

        if (blockEnd == reinterpret_cast<char*>(current))
        {
            block->size += sizeof(FreeBlock) + current->size;
            block->next = current->next;
        }
    }

    // Merge with the previous block
    if (previous != nullptr)
    {
        char* previousEnd = reinterpret_cast<char*>(previous)
                          + sizeof(FreeBlock) + previous->size;

        if (previousEnd == reinterpret_cast<char*>(block))
        {
            previous->size += sizeof(FreeBlock) + block->size;
            previous->next = block->next;
        }
    }
}

MemoryPool::~MemoryPool()
{
    ::operator delete(memory);
}
