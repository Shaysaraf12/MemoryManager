
#include "MemoryPool.h"
#include <new>
#include <cstdint>
#include <stdexcept>
#include <limits>

MemoryPool::MemoryPool(std::size_t size)
    : poolSize(size)
{
    if (size <= sizeof(FreeBlock))
        throw std::invalid_argument("Memory pool is too small");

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
    {
        std::size_t padding = alignment - remainder;

        if (size > std::numeric_limits<std::size_t>::max() - padding)
            return nullptr;

        size += padding;
    }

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

    // Find the physical block that owns this exact allocation
    FreeBlock* block = reinterpret_cast<FreeBlock*>(memory);
    bool found = false;

    while (reinterpret_cast<std::uintptr_t>(block) < end)
    {
        void* blockData =
            reinterpret_cast<char*>(block) + sizeof(FreeBlock);

        if (blockData == ptr)
        {
            found = true;
            break;
        }

        std::size_t nextOffset =
            sizeof(FreeBlock) + block->size;

        if (nextOffset > end -
            reinterpret_cast<std::uintptr_t>(block))
            return;

        block = reinterpret_cast<FreeBlock*>(
            reinterpret_cast<char*>(block) + nextOffset
        );
    }

    if (!found || block->isFree)
        return;

    // Find the correct position in the free list
    FreeBlock* current = freeList;
    FreeBlock* previous = nullptr;

    while (current != nullptr &&
           reinterpret_cast<std::uintptr_t>(current) <
           reinterpret_cast<std::uintptr_t>(block))
    {
        previous = current;
        current = current->next;
    }

    // Mark the block as free
    block->isFree = true;
    block->next = current;

    if (previous == nullptr)
        freeList = block;
    else
        previous->next = block;

    // Merge with the next block
    if (current != nullptr)
    {
        char* blockEnd =
            reinterpret_cast<char*>(block)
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
        char* previousEnd =
            reinterpret_cast<char*>(previous)
            + sizeof(FreeBlock) + previous->size;

        if (previousEnd == reinterpret_cast<char*>(block))
        {
            previous->size += sizeof(FreeBlock) + block->size;
            previous->next = block->next;
        }
    }
}

std::size_t MemoryPool::getFreeMemory() const
{
    std::size_t totalFree = 0;

    const FreeBlock* current = freeList;

    while (current != nullptr)
    {
        totalFree += current->size;
        current = current->next;
    }

    return totalFree;
}

std::size_t MemoryPool::getLargestFreeBlock() const
{
    std::size_t largest = 0;

    const FreeBlock* current = freeList;

    while (current != nullptr)
    {
        if (current->size > largest)
            largest = current->size;

        current = current->next;
    }

    return largest;
}

std::size_t MemoryPool::getFreeBlockCount() const
{
    std::size_t count = 0;

    const FreeBlock* current = freeList;

    while (current != nullptr)
    {
        count++;
        current = current->next;
    }

    return count;
}

double MemoryPool::getFragmentation() const
{
    std::size_t totalFree = getFreeMemory();

    if (totalFree == 0)
        return 0.0;

    std::size_t largestBlock = getLargestFreeBlock();

    return 1.0 - (static_cast<double>(largestBlock) / totalFree);
}

MemoryPool::~MemoryPool()
{
    ::operator delete(memory);
}
