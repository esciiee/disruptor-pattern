cmake_minimum_required(VERSION 3.20)

project(Disruptor VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

include_directories(include)

add_compile_options(
    -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Wcast-align 
    -Wfloat-equal -Wnon-virtual-dtor -Wold-style-cast -Wsign-conversion
)

if(CMAKE_BUILD_TYPE STREQUAL "Release")
    add_compile_options(-O3 -march=native -mtune=native -DNDEBUG -ffast-math)
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=address,undefined)
endif()

add_executable(disruptor src/ring_buffer.cpp src/sequence.cpp src/barrier.cpp src/main.cpp)
