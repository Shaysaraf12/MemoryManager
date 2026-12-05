cmake_minimum_required(VERSION 3.16)

project(MemoryManager)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(MemoryManager
    src/main.cpp
    src/MemoryPool.cpp
    src/MemoryPoolStats.cpp
    src/MemoryPoolAllocation.cpp
)

target_include_directories(MemoryManager PRIVATE ${CMAKE_SOURCE_DIR}/include)

enable_testing()

find_package(GTest REQUIRED)

add_executable(MemoryPoolTests
    tests/MemoryPoolTests.cpp
    src/MemoryPool.cpp
    src/MemoryPoolStats.cpp
    src/MemoryPoolAllocation.cpp

)

target_include_directories(MemoryPoolTests PRIVATE include)

target_link_libraries(MemoryPoolTests
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(MemoryPoolTests)