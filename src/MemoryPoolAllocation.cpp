#include "MemoryPool.h"

MemoryPool::FreeBlock* MemoryPool::findSuitableBlock(std::size_t size, MemoryPool::FreeBlock*& previous)
{
    FreeBlock* current = freeList;
    FreeBlock* currentPrevious = nullptr;

    FreeBlock* bestBlock = nullptr;
    FreeBlock* bestPrevious = nullptr;

    while (current != nullptr)
    {
        if (current->size >= size)
        {
            if (allocationStrategy == AllocationStrategy::FirstFit)
            {
                previous = currentPrevious;
                return current;
            }

            if (bestBlock == nullptr ||
                (allocationStrategy == AllocationStrategy::BestFit && current->size < bestBlock->size) ||
                (allocationStrategy == AllocationStrategy::WorstFit && current->size > bestBlock->size))
            {
                bestBlock = current;
                bestPrevious = currentPrevious;
            }
        }

        currentPrevious = current;
        current = current->next;
    }

    previous = bestPrevious;
    return bestBlock;
}


void MemoryPool::setAllocationStrategy(AllocationStrategy strategy)
{
    std::lock_guard<std::mutex> lock(poolMutex);
    allocationStrategy = strategy;
}