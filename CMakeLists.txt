cmake_minimum_required(VERSION 3.10)
project(search_indexer CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_executable(search_indexer
    src/main.cpp
    src/InvertedIndex.cpp
)

target_include_directories(search_indexer PRIVATE include)
