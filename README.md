Initial project setup
Implement memory pool
Add allocation functionality
Implement deallocation
Add free list allocator
Add memory alignment
Add fragmentation statistics
Build Qt visualization
Add unit tests
## Thread Safety

MemoryPool supports concurrent access from multiple threads using mutex-based synchronization.

- Thread-safe memory allocation and deallocation.
- Thread-safe memory reallocation.
- Thread-safe memory statistics.
- Allocation strategy updates are synchronized.
- Internal helper functions avoid redundant locking.

Concurrency testing includes:
- Multiple threads allocating and freeing memory simultaneously.
- Verifying data integrity across concurrent allocations.
- Concurrent reallocation.
- Concurrent memory statistics queries.
