#include <gtest/gtest.h>
#include "MemoryPool.h"
#include <cstdint>
#include <cstddef>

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