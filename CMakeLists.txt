cmake_minimum_required(VERSION 3.16)

project(MemoryManager)
find_package(Threads REQUIRED)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


add_executable(MemoryManager
    src/main.cpp
    src/MemoryPool.cpp
    src/MemoryPoolStats.cpp
    src/MemoryPoolAllocation.cpp
    src/MemoryPoolHelpers.cpp

)

target_include_directories(MemoryManager PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_link_libraries(MemoryManager PRIVATE Threads::Threads)
enable_testing()

find_package(GTest REQUIRED)

add_executable(MemoryPoolTests
    tests/MemoryPoolTests.cpp
    src/MemoryPool.cpp
    src/MemoryPoolStats.cpp
    src/MemoryPoolAllocation.cpp
    src/MemoryPoolHelpers.cpp

)

target_include_directories(MemoryPoolTests PRIVATE include)

target_link_libraries(MemoryPoolTests
    GTest::gtest_main
    Threads::Threads
)

include(GoogleTest)
gtest_discover_tests(MemoryPoolTests)

# ---------- GUI (optional: built only when Qt6 is installed) ----------
find_package(Qt6 QUIET COMPONENTS Widgets)

if(Qt6_FOUND)
    add_executable(MemoryManagerGUI
        src/gui/main.cpp
        src/gui/MainWindow.cpp
        src/gui/ControlPanel.cpp
        src/gui/StatsPanel.cpp
        src/gui/UsageBar.cpp
        src/gui/AllocationsPanel.cpp
        src/gui/MemoryMapPanel.cpp
        src/gui/MemoryMapView.cpp
        src/gui/resources/gui.qrc
        src/MemoryPool.cpp
        src/MemoryPoolStats.cpp
        src/MemoryPoolAllocation.cpp
        src/MemoryPoolHelpers.cpp
    )

    set_target_properties(MemoryManagerGUI PROPERTIES
        AUTOMOC ON
        AUTORCC ON
    )

    target_include_directories(MemoryManagerGUI PRIVATE
        ${CMAKE_SOURCE_DIR}/include
        ${CMAKE_SOURCE_DIR}/src/gui
    )

    target_link_libraries(MemoryManagerGUI PRIVATE Qt6::Widgets Threads::Threads)
else()
    message(STATUS "Qt6 not found - skipping MemoryManagerGUI")
endif()
