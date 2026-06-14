cmake_minimum_required(VERSION 3.5)

project(fibers)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Tests rely on assert() to detect failures, so keep asserts enabled
# regardless of the build type (Release/RelWithDebInfo define NDEBUG).
add_compile_options(-UNDEBUG)

add_executable(tests src/async.cpp src/epoll.cpp src/fibers.cpp src/tests.cpp)
