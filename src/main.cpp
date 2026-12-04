#include "MemoryPool.h"
#include <iostream>

int main()
{
    MemoryPool pool(1024);

    void* ptr1 = pool.allocate(100);
    void* ptr2 = pool.allocate(200);

    std::cout << "Allocation 1: " << (ptr1 != nullptr) << '\n';
    std::cout << "Allocation 2: " << (ptr2 != nullptr) << '\n';

    return 0;
}