#include "MemoryPool.h"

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

void MemoryPool::calculateMemoryUsage(std::size_t& usedMemory,std::size_t& metadataOverhead) const
{
    usedMemory = 0;
    metadataOverhead = 0;

    std::size_t offset = 0;

    const char* base = static_cast<const char*>(memory);
    const FreeBlock* current =
        reinterpret_cast<const FreeBlock*>(base);

    while (offset < poolSize)
    {
        if (poolSize - offset < sizeof(FreeBlock))
            break;

        if (current->size > poolSize - offset - sizeof(FreeBlock))
            break;

        metadataOverhead += sizeof(FreeBlock);

        if (!current->isFree)
            usedMemory += current->size;

        std::size_t blockSize = sizeof(FreeBlock) + current->size;
        offset += blockSize;

        current = reinterpret_cast<const FreeBlock*>(base + offset);
    }
}

std::size_t MemoryPool::getUsedMemory() const
{
    std::size_t usedMemory;
    std::size_t metadataOverhead;

    calculateMemoryUsage(usedMemory, metadataOverhead);

    return usedMemory;
}

std::size_t MemoryPool::getMetadataOverhead() const
{
    std::size_t usedMemory;
    std::size_t metadataOverhead;

    calculateMemoryUsage(usedMemory, metadataOverhead);

    return metadataOverhead;
}


std::size_t MemoryPool::getAllocationCount() const
{
    std::size_t count = 0;
    std::size_t offset = 0;

    const char* base = static_cast<const char*>(memory);
    const FreeBlock* current =
        reinterpret_cast<const FreeBlock*>(base);

    while (offset < poolSize)
    {
        if (poolSize - offset < sizeof(FreeBlock))
            break;

        if (current->size > poolSize - offset - sizeof(FreeBlock))
            break;

        if (!current->isFree)
            count++;

        std::size_t blockSize = sizeof(FreeBlock) + current->size;
        offset += blockSize;

        current = reinterpret_cast<const FreeBlock*>(base + offset);
    }

    return count;
}


std::size_t MemoryPool::getPeakUsedMemory() const
{
    return peakUsedMemory;
}