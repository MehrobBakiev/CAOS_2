cmake_minimum_required(VERSION 3.25)

project(caos-hw)

include(cmake/compile.cmake)
include(cmake/dependencies.cmake)

add_subdirectory(src)
add_subdirectory(tests)
