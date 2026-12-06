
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

void* MemoryPool::allocateInternal(std::size_t size)
{
    if (size == 0)
        return nullptr;

    std::size_t requestedSize = size;

    if (!alignSize(size))
        return nullptr;

    FreeBlock* previous = nullptr;
    FreeBlock* current = findSuitableBlock(size, previous);

    if (current == nullptr)
        return nullptr;

    void* allocatedMemory = blockToData(current);

    current->isFree = false;
    current->requestedSize = requestedSize;

    FreeBlock* newBlock = splitBlock(current, size);

    if (newBlock != nullptr)
    {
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

    std::size_t currentUsedMemory;
    std::size_t metadataOverhead;

    calculateMemoryUsage(currentUsedMemory, metadataOverhead);

    if (currentUsedMemory > peakUsedMemory)
        peakUsedMemory = currentUsedMemory;

    return allocatedMemory;
}



void MemoryPool::deallocateInternal(void* ptr)
{
    if (ptr == nullptr)
        return;

    FreeBlock* block = findBlock(ptr);

    if (block == nullptr || block->isFree)
        return;

    block->isFree = true;
    block->requestedSize = 0;

    insertFreeBlock(block);
    coalesce();
}


void* MemoryPool::reallocate(void* ptr, std::size_t newSize)
{
    std::lock_guard<std::mutex> lock(poolMutex);
    if (ptr == nullptr)
        return allocateInternal(newSize);

    if (newSize == 0)
    {
        deallocateInternal(ptr);
        return nullptr;
    }

    FreeBlock* block = findBlock(ptr);

    if (block == nullptr || block->isFree)
        return nullptr;

    std::size_t alignedNewSize = newSize;

    if (!alignSize(alignedNewSize))
        return nullptr;

    // SHRINK
    if (newSize <= block->size)
    {
        FreeBlock* newBlock = splitBlock(block, alignedNewSize);

        if (newBlock != nullptr)
        {
            block->requestedSize = newSize;
            insertFreeBlock(newBlock);
            coalesce();
        }
        else
        {
            block->requestedSize = newSize;
        }

        return ptr;
    }

    // GROW IN PLACE
    FreeBlock* next = nextBlock(block);

    if (next != nullptr && next->isFree)
    {
        std::size_t combinedSize =
            block->size + sizeof(FreeBlock) + next->size;

        if (combinedSize >= alignedNewSize && removeFromFreeList(next))
        {
            block->size = combinedSize;
            block->requestedSize = newSize;

            FreeBlock* newBlock = splitBlock(block, alignedNewSize);

            if (newBlock != nullptr)
            {
                insertFreeBlock(newBlock);
                coalesce();
            }

            return ptr;
        }
    }

    // FALLBACK: Allocate a new block and copy data
    void* newPtr = allocateInternal(newSize);
    if (newPtr == nullptr)
        return nullptr;

    std::size_t copySize = block->requestedSize;

    if (newSize < copySize)
        copySize = newSize;

    std::memcpy(newPtr, ptr, copySize);

    deallocateInternal(ptr);

    return newPtr;
}

void* MemoryPool::allocate(std::size_t size)
{
    std::lock_guard<std::mutex> lock(poolMutex);
    return allocateInternal(size);
}

void MemoryPool::deallocate(void* ptr)
{
    std::lock_guard<std::mutex> lock(poolMutex);
    deallocateInternal(ptr);
}


MemoryPool::~MemoryPool()
{
    ::operator delete(memory);
}
