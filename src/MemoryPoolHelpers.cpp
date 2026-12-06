#include "MemoryPool.h"
#include <limits>
#include <cstdint>
#include <new>

void* MemoryPool::blockToData(FreeBlock* block) const
{
    return reinterpret_cast<char*>(block) + sizeof(FreeBlock);
}


MemoryPool::FreeBlock* MemoryPool::nextBlock(FreeBlock* block) const
{
    std::uintptr_t poolStart = reinterpret_cast<std::uintptr_t>(memory);
    std::uintptr_t poolEnd = poolStart + poolSize;
    std::uintptr_t blockAddress = reinterpret_cast<std::uintptr_t>(block);

    if (blockAddress < poolStart || blockAddress > poolEnd)
        return nullptr;

    if (poolEnd - blockAddress < sizeof(FreeBlock))
        return nullptr;

    std::uintptr_t dataAddress = blockAddress + sizeof(FreeBlock);

    if (block->size > poolEnd - dataAddress)
        return nullptr;

    std::uintptr_t nextAddress = dataAddress + block->size;

    if (poolEnd - nextAddress < sizeof(FreeBlock))
        return nullptr;

    return reinterpret_cast<FreeBlock*>(nextAddress);
}

bool MemoryPool::alignSize(std::size_t& size) const
{
    constexpr std::size_t alignment = alignof(std::max_align_t);
    std::size_t remainder = size % alignment;

    if (remainder == 0)
        return true;

    std::size_t padding = alignment - remainder;

    if (size > std::numeric_limits<std::size_t>::max() - padding)
        return false;

    size += padding;
    return true;
}

MemoryPool::FreeBlock* MemoryPool::findBlock(void* ptr) const
{
    FreeBlock* current = reinterpret_cast<FreeBlock*>(memory);

    while (current != nullptr)
    {
        if (blockToData(current) == ptr)
            return current;

        current = nextBlock(current);
    }

    return nullptr;
}

MemoryPool::FreeBlock* MemoryPool::splitBlock(FreeBlock* block, std::size_t newSize) const
{
    constexpr std::size_t alignment = alignof(std::max_align_t);

    if (newSize > block->size) return nullptr;

    if (block->size - newSize < sizeof(FreeBlock) + alignment)
        return nullptr;

    std::size_t originalSize = block->size;

    FreeBlock* newBlock = new (
        reinterpret_cast<char*>(block) + sizeof(FreeBlock) + newSize
    ) FreeBlock;

    newBlock->size = originalSize - newSize - sizeof(FreeBlock);
    newBlock->requestedSize = 0;
    newBlock->next = block->next;
    newBlock->isFree = true;

    block->size = newSize;

    return newBlock;
}


void MemoryPool::insertFreeBlock(FreeBlock* block)
{
    FreeBlock* current = freeList;
    FreeBlock* previous = nullptr;

    while (current != nullptr &&
           reinterpret_cast<std::uintptr_t>(current) < reinterpret_cast<std::uintptr_t>(block))
    {
        previous = current;
        current = current->next;
    }

    block->next = current;

    if (previous == nullptr)
        freeList = block;
    else
        previous->next = block;
}

void MemoryPool::coalesce()
{
    FreeBlock* current = freeList;

    while (current != nullptr && current->next != nullptr)
    {
        if (nextBlock(current) == current->next)
        {
            current->size += sizeof(FreeBlock) + current->next->size;
            current->next = current->next->next;
        }
        else
        {
            current = current->next;
        }
    }
}

bool MemoryPool::removeFromFreeList(FreeBlock* block)
{
    FreeBlock* current = freeList;
    FreeBlock* previous = nullptr;

    while (current != nullptr && current != block)
    {
        previous = current;
        current = current->next;
    }

    if (current == nullptr)
        return false;

    if (previous == nullptr)
        freeList = current->next;
    else
        previous->next = current->next;

    current->next = nullptr;

    return true;
}