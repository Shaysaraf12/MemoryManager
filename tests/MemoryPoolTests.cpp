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