# A project of its own, which uses an installed CLEED:
#   cmake -S . -B build -DCMAKE_PREFIX_PATH=<folder of CLEED>
#   cmake --build build
cmake_minimum_required(VERSION 3.16)
project(compare C CXX)
set(CMAKE_CXX_STANDARD 11)

find_package(cleed CONFIG REQUIRED)
add_executable(compare compare.c)
target_link_libraries(compare PRIVATE cleed::cleed_core)
if(TARGET cleed::cleed_core_static)     # an installation can have only the shared library
    add_executable(compare_static compare.cpp)
    target_link_libraries(compare_static PRIVATE cleed::cleed_core_static)
endif()
