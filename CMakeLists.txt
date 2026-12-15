cmake_minimum_required(VERSION 3.10)

project(AdaptiveCacheEngine)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

set(CORE_SOURCES
    src/CacheBase.cpp
    src/DoublyLinkedList.cpp
    src/HashTable.cpp
    src/FIFO.cpp
    src/LRU.cpp
    src/Adaptive.cpp
    src/WorkLoad.cpp
)

add_executable(adaptive_cache_engine
    src/main.cpp
    ${CORE_SOURCES}
)

enable_testing()

add_executable(fifo_tests
    tests/FIFOTests.cpp
    ${CORE_SOURCES}
)

add_test(
    NAME FIFO_Tests
    COMMAND fifo_tests
)

add_executable(lru_tests
    tests/LRUTests.cpp
    ${CORE_SOURCES}
)

add_test(
    NAME LRU_Tests
    COMMAND lru_tests
)

add_executable(adaptive_tests
    tests/AdaptiveTests.cpp
    ${CORE_SOURCES}
)

add_test(
    NAME Adaptive_Tests
    COMMAND adaptive_tests
)

add_executable(workload_tests
    tests/WorkloadTests.cpp
    src/WorkLoad.cpp
)

add_test(
    NAME Workload_Tests
    COMMAND workload_tests
)

add_executable(datastructures_tests
    tests/DataStructuresTests.cpp
    ${CORE_SOURCES}
)

add_test(
    NAME DataStructures_Tests
    COMMAND datastructures_tests
)
