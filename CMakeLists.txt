cmake_minimum_required(VERSION 3.16)
project(DiVi CXX)

set(CMAKE_CXX_STANDARD 17)

find_package(Curses REQUIRED)
include_directories(${CURSES_INCLUDE_DIR})

add_executable(DiVi main.cpp
        layout.cpp
        layout.hpp)
target_link_libraries(DiVi ${CURSES_LIBRARIES})
