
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

    FreeBlock* previous = nullptr;
    FreeBlock* current = findSuitableBlock(size, previous);

    if (current == nullptr)
        return nullptr;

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
        peakUsedMemory = currentUsedMemory;

    return allocatedMemory;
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
    if (ptr == nullptr)
        return allocate(newSize);

    if (newSize == 0)
    {
        deallocate(ptr);
        return nullptr;
    }

    std::uintptr_t poolStart = reinterpret_cast<std::uintptr_t>(memory);
    std::uintptr_t poolEnd = poolStart + poolSize;
    std::uintptr_t ptrAddress = reinterpret_cast<std::uintptr_t>(ptr);

    // Find the physical block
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

    if (block == nullptr || block->isFree)
        return nullptr;

    constexpr std::size_t alignment = alignof(std::max_align_t);

    // Align the requested size
    std::size_t alignedNewSize = newSize;
    std::size_t remainder = alignedNewSize % alignment;

    if (remainder != 0)
    {
        std::size_t padding = alignment - remainder;

        if (alignedNewSize >
            std::numeric_limits<std::size_t>::max() - padding)
            return nullptr;

        alignedNewSize += padding;
    }

    // SHRINK
    if (newSize <= block->size)
    {
        if (alignedNewSize <= block->size &&
            block->size - alignedNewSize >= sizeof(FreeBlock) + alignment)
        {
            std::size_t originalSize = block->size;

            FreeBlock* newBlock = new (
                reinterpret_cast<char*>(block)
                + sizeof(FreeBlock) + alignedNewSize
            ) FreeBlock;

            newBlock->size =
                originalSize - alignedNewSize - sizeof(FreeBlock);

            newBlock->next = nullptr;
            newBlock->isFree = false;
            newBlock->requestedSize = 0;

            block->size = alignedNewSize;
            block->requestedSize = newSize;

            void* releasedMemory =
                reinterpret_cast<char*>(newBlock) + sizeof(FreeBlock);

            deallocate(releasedMemory);
        }
        else
        {
            block->requestedSize = newSize;
        }

        return ptr;
    }

    // GROW IN PLACE
    std::uintptr_t nextAddress =
        currentAddress + sizeof(FreeBlock) + block->size;

    if (nextAddress < poolEnd &&
        poolEnd - nextAddress >= sizeof(FreeBlock))
    {
        FreeBlock* nextBlock =
            reinterpret_cast<FreeBlock*>(nextAddress);

        if (nextBlock->isFree)
        {
            std::size_t combinedSize =
                block->size + sizeof(FreeBlock) + nextBlock->size;

            if (combinedSize >= alignedNewSize)
            {
                // Remove nextBlock from the free list
                FreeBlock* previous = nullptr;
                FreeBlock* current = freeList;

                while (current != nullptr && current != nextBlock)
                {
                    previous = current;
                    current = current->next;
                }

                if (current == nextBlock)
                {
                    if (previous == nullptr)
                        freeList = nextBlock->next;
                    else
                        previous->next = nextBlock->next;

                    block->size = combinedSize;
                    block->requestedSize = newSize;

                    // Split remaining space if possible
                    if (combinedSize - alignedNewSize >=
                        sizeof(FreeBlock) + alignment)
                    {
                        FreeBlock* newBlock = new (
                            reinterpret_cast<char*>(block)
                            + sizeof(FreeBlock) + alignedNewSize
                        ) FreeBlock;

                        newBlock->size =
                            combinedSize - alignedNewSize - sizeof(FreeBlock);

                        newBlock->next = nullptr;
                        newBlock->isFree = false;
                        newBlock->requestedSize = 0;

                        block->size = alignedNewSize;

                        void* releasedMemory =
                            reinterpret_cast<char*>(newBlock)
                            + sizeof(FreeBlock);

                        deallocate(releasedMemory);
                    }

                    return ptr;
                }
            }
        }
    }

    // FALLBACK: Allocate a new block and copy data
    void* newPtr = allocate(newSize);

    if (newPtr == nullptr)
        return nullptr;

    std::size_t copySize = block->requestedSize;

    if (newSize < copySize)
        copySize = newSize;

    std::memcpy(newPtr, ptr, copySize);

    deallocate(ptr);

    return newPtr;
}


MemoryPool::~MemoryPool()
{
    ::operator delete(memory);
}
