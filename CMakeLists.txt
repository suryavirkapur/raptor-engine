cmake_minimum_required(VERSION 3.16)
project(raptor_engine VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_library(raptor_engine
    src/order_book.cpp
    src/csv_replay.cpp
)

target_include_directories(raptor_engine PUBLIC include)

target_compile_options(raptor_engine PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic -Wconversion -Wshadow>
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
)

add_executable(raptor src/main.cpp)
target_link_libraries(raptor PRIVATE raptor_engine)

add_executable(raptor_tests tests/order_book_tests.cpp)
target_link_libraries(raptor_tests PRIVATE raptor_engine)

add_executable(raptor_bench benchmarks/benchmark.cpp)
target_link_libraries(raptor_bench PRIVATE raptor_engine)

enable_testing()
add_test(NAME raptor_order_book_tests COMMAND raptor_tests)
