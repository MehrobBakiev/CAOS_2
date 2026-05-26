cmake_minimum_required(VERSION 3.5)

project(fibers)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(tests src/async.cpp src/epoll.cpp src/fibers.cpp src/tests.cpp)
