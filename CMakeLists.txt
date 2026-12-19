cmake_minimum_required(VERSION 3.16)
project(lab3_parallel LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_executable(lab3_parallel
    src/main.cpp
    src/processor.cpp
)

target_include_directories(lab3_parallel PRIVATE include)
target_link_libraries(lab3_parallel PRIVATE Threads::Threads)

if (CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(lab3_parallel PRIVATE -O2 -Wall -Wextra -pthread)
endif()