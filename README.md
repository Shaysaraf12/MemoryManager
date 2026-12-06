# MemoryManager

A custom memory allocator in C++17: a free-list memory pool with First / Best / Worst Fit strategies, block splitting and coalescing, thread safety, fragmentation statistics, and a Qt GUI that shows the pool live.

![MemoryManager GUI](docs/screenshot.png)

## Features

- **Free-list allocator** on top of one pre-allocated memory region
- **`allocate` / `deallocate` / `reallocate`**: blocks are split on allocation and merged with free neighbours on release; `reallocate` shrinks or grows in place when it can
- **Allocation strategies**: First Fit, Best Fit, Worst Fit, switchable at runtime
- **Alignment** to `alignof(std::max_align_t)`
- **Statistics**: used / free memory, largest free block, fragmentation, allocation count, free block count, metadata overhead, peak usage
- **Thread safe** (see below)
- **Qt 6 GUI** to allocate, free and resize interactively and watch the memory layout change
- **GoogleTest suite**, including a multi-threaded stress test

## GUI

The GUI talks to `MemoryPool` only through its public API.

- **Controls**: pool size, allocation size, allocation strategy, Allocate / Free all
- **Pool usage**: used, header and free bytes as one bar
- **Statistics cards**: every number `MemoryPool` exposes
- **Allocations**: every allocation made from the window, with Resize (`reallocate`) and Free (`deallocate`)
- **Memory map**: the whole pool block by block (header, used data, free data), built from `getBlocks()`. Hover a block to see its offset and sizes.

Try this: allocate several blocks, free every other one, and watch fragmentation rise and the map break into pieces. Then switch strategy and allocate again to compare where each strategy places the block.

## Build and run

### Requirements

- CMake 3.16+
- A C++17 compiler (GCC or Clang)
- GoogleTest (for the tests)
- Qt 6 Widgets (for the GUI only, optional)

On Ubuntu / WSL:

```bash
sudo apt install build-essential cmake libgtest-dev qt6-base-dev
```

### Build

```bash
git clone https://github.com/Shaysaraf12/MemoryManager.git
cd MemoryManager
cmake -S . -B build
cmake --build build
```

If Qt 6 is not installed, the GUI is skipped and the library and tests still build.

### Run

```bash
./build/MemoryManagerGUI     # GUI
./build/MemoryManager        # console demo
```

On WSL the GUI opens through WSLg (Windows 11). Nothing else needs to be set up.

### Tests

```bash
ctest --test-dir build --output-on-failure
```

## Project structure

```
include/MemoryPool.h           public API
src/MemoryPool.cpp             constructor, allocate / deallocate / reallocate
src/MemoryPoolAllocation.cpp   strategy selection (First / Best / Worst Fit)
src/MemoryPoolHelpers.cpp      block helpers: split, coalesce, free-list operations
src/MemoryPoolStats.cpp        statistics and getBlocks()
src/gui/                       Qt GUI
tests/MemoryPoolTests.cpp      GoogleTest suite
```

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

The test suite also runs clean under ThreadSanitizer (`-fsanitize=thread`).

## Roadmap

- [x] Memory pool with a free-list allocator
- [x] Allocation, deallocation and reallocation
- [x] Memory alignment
- [x] Fragmentation statistics
- [x] First / Best / Worst Fit strategies
- [x] Unit tests
- [x] Thread safety
- [x] Qt visualization
