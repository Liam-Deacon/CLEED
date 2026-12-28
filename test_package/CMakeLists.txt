cmake_minimum_required(VERSION 3.16)
project(test_package C)

find_package(cleed CONFIG REQUIRED)
add_executable(compare ../examples/library/compare.c)
target_link_libraries(compare PRIVATE cleed::cleed_core)
