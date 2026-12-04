
#include "MemoryPool.h"
#include <new>
#include <cstdint>
#include <stdexcept>
#include <limits>
#include <cstring>

MemoryPool::MemoryPool(std::size_t size)
    : poolSize(size),peakUsedMemory(0)
{
    if (size <= sizeof(FreeBlock))
        throw std::invalid_argument("Memory pool is too small");

    memory = ::operator new(size);

    freeList = new (memory) FreeBlock;
    freeList->size = size - sizeof(FreeBlock);
    freeList->next = nullptr;
    freeList->isFree = true;
    freeList->requestedSize = 0;
}

void* MemoryPool::allocate(std::size_t size)
{
    if (size == 0)
        return nullptr;
    std::size_t requestedSize = size;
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
            current->requestedSize = requestedSize;

            if (current->size - size >= sizeof(FreeBlock) + alignment)
            {
                std::size_t originalSize = current->size;

                FreeBlock* newBlock = new (
                    reinterpret_cast<char*>(current)
                    + sizeof(FreeBlock) + size
                ) FreeBlock;

                newBlock->size = originalSize - size - sizeof(FreeBlock);
                newBlock->requestedSize = 0;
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
            
            std::size_t currentUsedMemory = getUsedMemory();

            if (currentUsedMemory > peakUsedMemory)
            {
                peakUsedMemory = currentUsedMemory;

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
    block->requestedSize = 0;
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

void* MemoryPool::reallocate(void* ptr, std::size_t newSize)
{
    // Case 1: Behave like allocate
    if (ptr == nullptr)
        return allocate(newSize);

    // Case 2: Free the existing block
    if (newSize == 0)
    {
        deallocate(ptr);
        return nullptr;
    }

    // Find the block that owns this pointer
    std::uintptr_t poolStart = reinterpret_cast<std::uintptr_t>(memory);
    std::uintptr_t poolEnd = poolStart + poolSize;
    std::uintptr_t ptrAddress = reinterpret_cast<std::uintptr_t>(ptr);

    FreeBlock* block = nullptr;
    std::uintptr_t currentAddress = poolStart;

    while (currentAddress < poolEnd)
    {
        if (poolEnd - currentAddress < sizeof(FreeBlock))
            return nullptr;

        FreeBlock* current = reinterpret_cast<FreeBlock*>(currentAddress);

        std::uintptr_t payloadAddress =
            currentAddress + sizeof(FreeBlock);

        if (payloadAddress == ptrAddress)
        {
            block = current;
            break;
        }

        if (current->size > poolEnd - payloadAddress)
            return nullptr;

        currentAddress = payloadAddress + current->size;
    }

    // Invalid pointer or already freed block
    if (block == nullptr || block->isFree)
        return nullptr;

    // Case 3: Existing block has enough capacity
    if (newSize <= block->size)
    {
        block->requestedSize = newSize;
        return ptr;
    }

    // Case 4: Allocate a new block
    void* newPtr = allocate(newSize);

    // Allocation failed - keep the old block
    if (newPtr == nullptr)
        return nullptr;

    // Copy the data that fits in the new block
    std::size_t copySize = block->requestedSize;

    if (newSize < copySize)
        copySize = newSize;

    std::memcpy(newPtr, ptr, copySize);

    // Release the old block
    deallocate(ptr);

    return newPtr;
}

MemoryPool::~MemoryPool()
{
    ::operator delete(memory);
}
