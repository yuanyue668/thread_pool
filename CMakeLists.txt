# CMake entry point
cmake_minimum_required(VERSION 3.5)
project(thread-pool)

## Add headers files
include_directories(
  include/
)

set(HEADERS include/safe_queue.h include/thread_pool.h)

set(SOURCES example/main.cpp)

set(CMAKE_CXX_FLAGS -pthread)

add_compile_options(
  -std=c++11
  # -D_DEBUG
  # -g
)

# Example executable
add_executable(main ${HEADERS} ${SOURCES})
target_link_libraries(main)

# Test executable
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/tests/test_thread_pool.cpp)
  add_executable(test_thread_pool ${HEADERS} tests/test_thread_pool.cpp)
  target_link_libraries(test_thread_pool)
endif()
