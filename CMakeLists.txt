cmake_minimum_required(VERSION 3.10)
project(tinyraytracer CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenMP REQUIRED)
add_executable(tinyraytracer tinyraytracer.cpp)
target_compile_options(tinyraytracer PRIVATE -O3 -Wall -Wextra)
target_link_libraries(tinyraytracer PRIVATE OpenMP::OpenMP_CXX)
