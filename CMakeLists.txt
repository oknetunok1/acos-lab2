cmake_minimum_required(VERSION 3.16)
project(substring_search_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(substring_search OBJECT src/substring_search.cpp)
target_include_directories(substring_search PUBLIC include)
target_link_libraries(substring_search PUBLIC Threads::Threads)

add_executable(search_benchmark src/benchmark.cpp)
target_link_libraries(search_benchmark PRIVATE substring_search)

include(CTest)
if(BUILD_TESTING)
    add_executable(search_tests tests/substring_search_tests.cpp)
    target_link_libraries(search_tests PRIVATE substring_search)
    add_test(NAME substring_search_correctness COMMAND search_tests)
endif()
