#include <gtest/gtest.h>
#include "MemoryPool.h"
#include <cstdint>
#include <cstddef>
#include <cstring>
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