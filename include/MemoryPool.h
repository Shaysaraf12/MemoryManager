
#pragma once

#include <cstddef>

class MemoryPool
{
public:
    explicit MemoryPool(std::size_t size);
    ~MemoryPool();

    MemoryPool(const MemoryPool&) = delete;
    MemoryPool& operator=(const MemoryPool&) = delete;

private:
    void* memory;
    std::size_t poolSize;
};
