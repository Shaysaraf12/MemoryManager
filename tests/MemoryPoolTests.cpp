#include <gtest/gtest.h>
#include "MemoryPool.h"
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <thread>
#include <vector>

TEST(MemoryPoolTest, AllocateReturnsValidPointer)
{
    MemoryPool pool(1024);

    void* ptr = pool.allocate(100);

    EXPECT_NE(ptr, nullptr);
}

TEST(MemoryPoolTest, MultipleAllocationsReturnDifferentPointers)
{
    MemoryPool pool(1024);

    void* ptr1 = pool.allocate(100);
    void* ptr2 = pool.allocate(100);

    EXPECT_NE(ptr1, nullptr);
    EXPECT_NE(ptr2, nullptr);
    EXPECT_NE(ptr1, ptr2);
}

TEST(MemoryPoolTest, ReturnsNullWhenPoolIsTooSmall)
{
    MemoryPool pool(1024);

    void* ptr = pool.allocate(2000);

    EXPECT_EQ(ptr, nullptr);
}



TEST(MemoryPoolTest, AllocationIsAligned)
{
    MemoryPool pool(1024);

    void* ptr = pool.allocate(100);

    ASSERT_NE(ptr, nullptr);

    EXPECT_EQ(
        reinterpret_cast<std::uintptr_t>(ptr) % alignof(std::max_align_t),
        0
    );
}

TEST(MemoryPoolTest, GetFreeMemory)
{
    MemoryPool pool(1024);

    std::size_t initialFree = pool.getFreeMemory();

    void* ptr = pool.allocate(100);

    EXPECT_NE(ptr, nullptr);
    EXPECT_LT(pool.getFreeMemory(), initialFree);

    pool.deallocate(ptr);

    EXPECT_EQ(pool.getFreeMemory(), initialFree);
}


TEST(MemoryPoolTest, GetLargestFreeBlock)
{
    MemoryPool pool(1024);

    std::size_t initialLargest = pool.getLargestFreeBlock();

    void* ptr = pool.allocate(100);

    EXPECT_NE(ptr, nullptr);
    EXPECT_LT(pool.getLargestFreeBlock(), initialLargest);

    pool.deallocate(ptr);

    EXPECT_EQ(pool.getLargestFreeBlock(), initialLargest);
}


TEST(MemoryPoolTest, GetFragmentation)
{
    MemoryPool pool(1024);

    EXPECT_DOUBLE_EQ(pool.getFragmentation(), 0.0);

    void* ptr1 = pool.allocate(100);
    void* ptr2 = pool.allocate(100);

    EXPECT_NE(ptr1, nullptr);
    EXPECT_NE(ptr2, nullptr);

    pool.deallocate(ptr1);

    EXPECT_GT(pool.getFragmentation(), 0.0);

    pool.deallocate(ptr2);

    EXPECT_DOUBLE_EQ(pool.getFragmentation(), 0.0);
}

TEST(MemoryPoolTest, SplitsFreeBlock)
{
    MemoryPool pool(1024);

    std::size_t initialLargest = pool.getLargestFreeBlock();

    void* ptr = pool.allocate(100);

    ASSERT_NE(ptr, nullptr);

    EXPECT_LT(pool.getLargestFreeBlock(), initialLargest);
    EXPECT_EQ(pool.getFreeBlockCount(), 1);
}

TEST(MemoryPoolTest, MergesAdjacentFreeBlocks)
{
    MemoryPool pool(1024);

    void* ptr1 = pool.allocate(100);
    void* ptr2 = pool.allocate(100);

    ASSERT_NE(ptr1, nullptr);
    ASSERT_NE(ptr2, nullptr);

    pool.deallocate(ptr1);
    pool.deallocate(ptr2);

    EXPECT_EQ(pool.getFreeBlockCount(), 1);
    EXPECT_EQ(pool.getLargestFreeBlock(), pool.getFreeMemory());
}

TEST(MemoryPoolTests, MemoryUsageAddsUpToPoolSize)
{
    MemoryPool pool(1024);

    void* ptr1 = pool.allocate(100);
    void* ptr2 = pool.allocate(200);

    EXPECT_EQ(
        pool.getUsedMemory() +
        pool.getFreeMemory() +
        pool.getMetadataOverhead(),
        1024
    );

    pool.deallocate(ptr1);
    pool.deallocate(ptr2);

    EXPECT_EQ(
        pool.getUsedMemory() +
        pool.getFreeMemory() +
        pool.getMetadataOverhead(),
        1024
    );
}


TEST(MemoryPoolTests, GetAllocationCount)
{
    MemoryPool pool(1024);

    EXPECT_EQ(pool.getAllocationCount(), 0);

    void* ptr1 = pool.allocate(100);
    void* ptr2 = pool.allocate(200);

    EXPECT_EQ(pool.getAllocationCount(), 2);

    pool.deallocate(ptr1);

    EXPECT_EQ(pool.getAllocationCount(), 1);

    pool.deallocate(ptr2);

    EXPECT_EQ(pool.getAllocationCount(), 0);
}

TEST(MemoryPoolTests, GetPeakUsedMemory)
{
    MemoryPool pool(1024);

    EXPECT_EQ(pool.getPeakUsedMemory(), 0);

    void* ptr1 = pool.allocate(100);
    EXPECT_EQ(pool.getPeakUsedMemory(), pool.getUsedMemory());

    void* ptr2 = pool.allocate(200);
    std::size_t peak = pool.getPeakUsedMemory();

    EXPECT_EQ(peak, pool.getUsedMemory());

    pool.deallocate(ptr2);

    EXPECT_EQ(pool.getPeakUsedMemory(), peak);

    pool.deallocate(ptr1);

    EXPECT_EQ(pool.getPeakUsedMemory(), peak);
}


TEST(MemoryPoolTests, ReallocateMovesDataWhenGrowing)
{
    MemoryPool pool(1024);

    void* ptr = pool.allocate(100);
    ASSERT_NE(ptr, nullptr);

    std::memset(ptr, 42, 100);

    void* newPtr = pool.reallocate(ptr, 200);

    ASSERT_NE(newPtr, nullptr);

    unsigned char* data = static_cast<unsigned char*>(newPtr);

    for (std::size_t i = 0; i < 100; i++)
        EXPECT_EQ(data[i], 42);
}

TEST(MemoryPoolTest, ReallocateShrinksBlock)
{
    MemoryPool pool(1024);

    void* ptr = pool.allocate(200);
    ASSERT_NE(ptr, nullptr);

    std::size_t freeMemoryBefore = pool.getFreeMemory();

    std::memset(ptr, 42, 100);

    void* newPtr = pool.reallocate(ptr, 100);

    ASSERT_NE(newPtr, nullptr);
    EXPECT_EQ(newPtr, ptr);
    EXPECT_GT(pool.getFreeMemory(), freeMemoryBefore);

    unsigned char* data = static_cast<unsigned char*>(newPtr);
    for (int i = 0; i < 100; i++)
        EXPECT_EQ(data[i], 42);
}
TEST(MemoryPoolTest, ReallocateShrinkCoalescesWithNextFreeBlock)
{
    MemoryPool pool(1024);

    void* ptr1 = pool.allocate(200);
    void* ptr2 = pool.allocate(200);

    ASSERT_NE(ptr1, nullptr);
    ASSERT_NE(ptr2, nullptr);

    pool.deallocate(ptr2);

    std::size_t freeBlocksBefore = pool.getFreeBlockCount();

    void* newPtr = pool.reallocate(ptr1, 100);

    ASSERT_NE(newPtr, nullptr);

    EXPECT_EQ(pool.getFreeBlockCount(), freeBlocksBefore);
}

TEST(MemoryPoolTests, ReallocateFailsAndPreservesOldBlock)
{
    MemoryPool pool(256);

    void* ptr = pool.allocate(100);
    ASSERT_NE(ptr, nullptr);

    std::memset(ptr, 42, 100);

    void* newPtr = pool.reallocate(ptr, 1000);

    EXPECT_EQ(newPtr, nullptr);

    unsigned char* data = static_cast<unsigned char*>(ptr);

    for (std::size_t i = 0; i < 100; i++)
        EXPECT_EQ(data[i], 42);
}


TEST(MemoryPoolTests, ReallocateWithNullptr)
{
    MemoryPool pool(1024);

    void* ptr = pool.reallocate(nullptr, 100);

    EXPECT_NE(ptr, nullptr);
    EXPECT_EQ(pool.getAllocationCount(), 1);
}

TEST(MemoryPoolTests, ReallocateWithZeroSize)
{
    MemoryPool pool(1024);

    void* ptr = pool.allocate(100);
    ASSERT_NE(ptr, nullptr);

    void* newPtr = pool.reallocate(ptr, 0);

    EXPECT_EQ(newPtr, nullptr);
    EXPECT_EQ(pool.getAllocationCount(), 0);
}


TEST(MemoryPoolTest, ReallocateGrowsInPlace)
{
    MemoryPool pool(1024);

    void* ptr1 = pool.allocate(100);
    void* ptr2 = pool.allocate(200);

    ASSERT_NE(ptr1, nullptr);
    ASSERT_NE(ptr2, nullptr);

    std::memset(ptr1, 42, 100);
    pool.deallocate(ptr2);

    void* newPtr = pool.reallocate(ptr1, 250);

    ASSERT_NE(newPtr, nullptr);
    EXPECT_EQ(newPtr, ptr1);

    unsigned char* data = static_cast<unsigned char*>(newPtr);
    for (int i = 0; i < 100; i++)
        EXPECT_EQ(data[i], 42);
}

TEST(MemoryPoolTest, ReallocateGrowsInPlaceAndSplitsRemainder)
{
    MemoryPool pool(1024);

    void* ptr1 = pool.allocate(100);
    void* ptr2 = pool.allocate(200);

    ASSERT_NE(ptr1, nullptr);
    ASSERT_NE(ptr2, nullptr);

    pool.deallocate(ptr2);

    std::size_t freeMemoryBefore = pool.getFreeMemory();

    void* newPtr = pool.reallocate(ptr1, 150);

    ASSERT_NE(newPtr, nullptr);
    EXPECT_EQ(newPtr, ptr1);
    EXPECT_LT(pool.getFreeMemory(), freeMemoryBefore);
    EXPECT_GT(pool.getFreeMemory(), 0);
}

TEST(MemoryPoolTest, ReallocateFallsBackWhenAdjacentBlockIsTooSmall)
{
    MemoryPool pool(2048);

    void* ptr1 = pool.allocate(100);
    void* ptr2 = pool.allocate(100);
    void* ptr3 = pool.allocate(100);

    ASSERT_NE(ptr1, nullptr);
    ASSERT_NE(ptr2, nullptr);
    ASSERT_NE(ptr3, nullptr);

    std::memset(ptr1, 42, 100);

    pool.deallocate(ptr2);

    void* newPtr = pool.reallocate(ptr1, 500);

    ASSERT_NE(newPtr, nullptr);
    EXPECT_NE(newPtr, ptr1);

    unsigned char* data = static_cast<unsigned char*>(newPtr);
    for (int i = 0; i < 100; i++)
        EXPECT_EQ(data[i], 42);
}

TEST(MemoryPoolTest, BestFitSelectsSmallestSuitableBlock)
{
    MemoryPool pool(4096);

    void* ptrA = pool.allocate(100);
    void* guardA = pool.allocate(100);
    void* ptrB = pool.allocate(200);
    void* guardB = pool.allocate(100);
    void* ptrC = pool.allocate(300);
    void* guardC = pool.allocate(100);

    ASSERT_NE(ptrA, nullptr);
    ASSERT_NE(guardA, nullptr);
    ASSERT_NE(ptrB, nullptr);
    ASSERT_NE(guardB, nullptr);
    ASSERT_NE(ptrC, nullptr);
    ASSERT_NE(guardC, nullptr);

    pool.deallocate(ptrA);
    pool.deallocate(ptrB);
    pool.deallocate(ptrC);

    pool.setAllocationStrategy(AllocationStrategy::BestFit);

    void* result = pool.allocate(180);

    EXPECT_EQ(result, ptrB);
}

TEST(MemoryPoolTest, WorstFitSelectsLargestSuitableBlock)
{
    MemoryPool pool(4096);

    void* ptrA = pool.allocate(100);
    void* guardA = pool.allocate(100);
    void* ptrB = pool.allocate(200);
    void* guardB = pool.allocate(100);
    void* ptrC = pool.allocate(300);
    void* guardC = pool.allocate(100);
    void* filler = pool.allocate(2736);

    ASSERT_NE(ptrA, nullptr);
    ASSERT_NE(guardA, nullptr);
    ASSERT_NE(ptrB, nullptr);
    ASSERT_NE(guardB, nullptr);
    ASSERT_NE(ptrC, nullptr);
    ASSERT_NE(guardC, nullptr);
    ASSERT_NE(filler, nullptr);

    pool.deallocate(ptrA);
    pool.deallocate(ptrB);
    pool.deallocate(ptrC);

    pool.setAllocationStrategy(AllocationStrategy::WorstFit);

    void* result = pool.allocate(180);

    EXPECT_EQ(result, ptrC);
}

TEST(MemoryPoolTest, FirstFitSelectsFirstSuitableBlock)
{
    MemoryPool pool(4096);

    void* ptrA = pool.allocate(200);
    void* guardA = pool.allocate(100);
    void* ptrB = pool.allocate(300);
    void* guardB = pool.allocate(100);

    ASSERT_NE(ptrA, nullptr);
    ASSERT_NE(guardA, nullptr);
    ASSERT_NE(ptrB, nullptr);
    ASSERT_NE(guardB, nullptr);

    void* filler = pool.allocate(3000);
    ASSERT_NE(filler, nullptr);

    pool.deallocate(ptrA);
    pool.deallocate(ptrB);

    pool.setAllocationStrategy(AllocationStrategy::FirstFit);

    void* result = pool.allocate(150);

    EXPECT_EQ(result, ptrA);
}

TEST(MemoryPoolTest, ReallocateDoesNotSplitWhenAlignedSizeExceedsBlock)
{
    MemoryPool pool(1000);

    void* ptr = pool.allocate(960);
    ASSERT_NE(ptr, nullptr);

    void* result = pool.reallocate(ptr, 964);

    EXPECT_EQ(result, ptr);
}




TEST(MemoryPoolTest, ThreadSafety)
{
    MemoryPool pool(1024 * 1024);

    const int threadCount = 4;
    std::vector<std::thread> threads;

    for (int i = 0; i < threadCount; i++)
    {
        threads.emplace_back([&pool, i]()
        {
            std::vector<void*> allocations;

            // Allocate 10 blocks
            for (int j = 0; j < 10; j++)
            {
                void* ptr = pool.allocate(64);

                if (ptr != nullptr)
                {
                    *static_cast<int*>(ptr) = i;
                    allocations.push_back(ptr);
                }
            }

            // Reallocate and verify data
            for (void* ptr : allocations)
            {
                EXPECT_EQ(*static_cast<int*>(ptr), i);

                void* newPtr = pool.reallocate(ptr, 128);

                EXPECT_NE(newPtr, nullptr);

                if (newPtr == nullptr)
                {
                    pool.deallocate(ptr);
                    continue;
                }
                EXPECT_EQ(*static_cast<int*>(newPtr), i);

                *static_cast<int*>(newPtr) = i;

                // Call getter while other threads are working
                std::size_t freeMemory = pool.getFreeMemory();
                EXPECT_LE(freeMemory, 1024 * 1024);

                pool.deallocate(newPtr);
            }
        });
    }

    for (std::thread& thread : threads)
        thread.join();

    EXPECT_EQ(pool.getAllocationCount(), 0);
}

TEST(MemoryPoolTest, GetBlocksDescribesLayout)
{
    MemoryPool pool(1024);

    void* a = pool.allocate(100);
    void* b = pool.allocate(200);
    pool.deallocate(a);

    std::vector<MemoryPool::BlockInfo> blocks = pool.getBlocks();

    ASSERT_EQ(blocks.size(), 3u);

    EXPECT_TRUE(blocks[0].isFree);
    EXPECT_FALSE(blocks[1].isFree);
    EXPECT_EQ(blocks[1].requestedSize, 200u);
    EXPECT_TRUE(blocks[2].isFree);

    EXPECT_EQ(blocks[0].offset, 0u);
    EXPECT_LT(blocks[0].offset, blocks[1].offset);
    EXPECT_LT(blocks[1].offset, blocks[2].offset);

    pool.deallocate(b);
}
