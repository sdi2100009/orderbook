cmake_minimum_required(VERSION 3.20)
project(orderbook CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic)

option(SANITIZE "Build with ASan + UBSan" OFF)
if(SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

include(FetchContent)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
FetchContent_MakeAvailable(googletest)

add_library(orderbook src/order_book.cpp)
target_include_directories(orderbook PUBLIC include)
add_executable(tests tests/test_order_book.cpp)
target_link_libraries(tests PRIVATE orderbook GTest::gtest_main)
add_executable(bench bench/bench_main.cpp)
target_link_libraries(bench PRIVATE orderbook)
enable_testing()
include(GoogleTest)
gtest_discover_tests(tests)
