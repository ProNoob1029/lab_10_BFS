cmake_minimum_required(VERSION 4.4)
project(lab_10_BFS)

set(CMAKE_CXX_STANDARD 20)

add_executable(lab_10_BFS main.cpp
        bfs.cpp
        Profiler.h
        bfs.h)
