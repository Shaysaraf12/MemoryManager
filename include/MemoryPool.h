
#pragma once

#include <mutex>
#include <cstddef>

enum class AllocationStrategy
{
    FirstFit,
    BestFit,
    WorstFit
};

class MemoryPool
{
private:
    void* memory;
    mutable std::mutex poolMutex;    
    std::size_t poolSize;
    std::size_t peakUsedMemory;
    AllocationStrategy allocationStrategy = AllocationStrategy::FirstFit;

    struct alignas(std::max_align_t) FreeBlock
    {
        std::size_t size;
        FreeBlock* next;
        bool isFree;
        std::size_t requestedSize;
    };

    FreeBlock* freeList = nullptr;

    FreeBlock* findSuitableBlock(std::size_t size, FreeBlock*& previous);

    // Helper functions
    FreeBlock* nextBlock(FreeBlock* block) const;
    FreeBlock* findBlock(void* ptr) const;
    FreeBlock* splitBlock(FreeBlock* block, std::size_t newSize) const;

    bool alignSize(std::size_t& size) const;
    bool removeFromFreeList(FreeBlock* block);

    void insertFreeBlock(FreeBlock* block);
    void coalesce();
    void* blockToData(FreeBlock* block) const;
    void* allocateInternal(std::size_t size);
    void deallocateInternal(void* ptr);
    void calculateMemoryUsage(std::size_t& usedMemory, std::size_t& metadataOverhead) const;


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

    void* allocate(std::size_t size);
    void deallocate(void* ptr);
    void* reallocate(void* ptr, std::size_t newSize);
    void setAllocationStrategy(AllocationStrategy strategy);
};
