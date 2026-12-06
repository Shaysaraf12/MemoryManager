#include "MemoryPool.h"

std::size_t MemoryPool::getFreeMemory() const
{
    std::lock_guard<std::mutex> lock(poolMutex);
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
    std::lock_guard<std::mutex> lock(poolMutex);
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
    std::lock_guard<std::mutex> lock(poolMutex);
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
    std::lock_guard<std::mutex> lock(poolMutex);

    std::size_t totalFree = 0;
    std::size_t largestBlock = 0;

    const FreeBlock* current = freeList;

    while (current != nullptr)
    {
        totalFree += current->size;

        if (current->size > largestBlock)
            largestBlock = current->size;

        current = current->next;
    }

    if (totalFree == 0)
        return 0.0;

    return 1.0 - (static_cast<double>(largestBlock) / totalFree);
}

void MemoryPool::calculateMemoryUsage(std::size_t& usedMemory, std::size_t& metadataOverhead) const
{
    usedMemory = 0;
    metadataOverhead = 0;

    FreeBlock* current = reinterpret_cast<FreeBlock*>(memory);

    while (current != nullptr)
    {
        metadataOverhead += sizeof(FreeBlock);

        if (!current->isFree)
            usedMemory += current->size;

        current = nextBlock(current);
    }
}

std::size_t MemoryPool::getUsedMemory() const
{
    std::lock_guard<std::mutex> lock(poolMutex);
    std::size_t usedMemory;
    std::size_t metadataOverhead;

    calculateMemoryUsage(usedMemory, metadataOverhead);

    return usedMemory;
}

std::size_t MemoryPool::getMetadataOverhead() const
{
    std::lock_guard<std::mutex> lock(poolMutex);
    std::size_t usedMemory;
    std::size_t metadataOverhead;

    calculateMemoryUsage(usedMemory, metadataOverhead);

    return metadataOverhead;
}


std::size_t MemoryPool::getAllocationCount() const
{
    std::lock_guard<std::mutex> lock(poolMutex);
    std::size_t count = 0;

    FreeBlock* current = reinterpret_cast<FreeBlock*>(memory);

    while (current != nullptr)
    {
        if (!current->isFree)
            count++;

        current = nextBlock(current);
    }

    return count;
}


std::size_t MemoryPool::getPeakUsedMemory() const
{
    std::lock_guard<std::mutex> lock(poolMutex);
    return peakUsedMemory;
}

std::vector<MemoryPool::BlockInfo> MemoryPool::getBlocks() const
{
    std::lock_guard<std::mutex> lock(poolMutex);

    std::vector<BlockInfo> blocks;

    const char* poolStart = static_cast<const char*>(memory);
    FreeBlock* current = reinterpret_cast<FreeBlock*>(memory);

    while (current != nullptr)
    {
        BlockInfo info;
        info.offset = static_cast<std::size_t>(reinterpret_cast<const char*>(current) - poolStart);
        info.size = current->size;
        info.requestedSize = current->requestedSize;
        info.isFree = current->isFree;

        blocks.push_back(info);

        current = nextBlock(current);
    }

    return blocks;
}