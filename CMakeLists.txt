cmake_minimum_required(VERSION 3.10)

project(AdaptiveCacheEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

# Source files shared by the application and tests
set(CORE_SOURCES
    src/CacheBase.cpp
    src/DoublyLinkedList.cpp
    src/HashTable.cpp
    src/FIFO.cpp
    src/LRU.cpp
)

# Main application
add_executable(adaptive_cache_engine
    src/main.cpp
    ${CORE_SOURCES}
)

# Automated tests
enable_testing()

add_executable(fifo_tests
    tests/FIFOTests.cpp
    ${CORE_SOURCES}
)

add_test(
    NAME FIFO_Tests
    COMMAND fifo_tests
)
