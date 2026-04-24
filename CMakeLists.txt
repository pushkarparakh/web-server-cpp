cmake_minimum_required(VERSION 3.10)
project(WebServerCpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Find the threading library (pthreads on Linux)
find_package(Threads REQUIRED)

# Main executable
add_executable(server
    src/main.cpp
    src/server.cpp
    src/threadpool.cpp
    src/http_parser.cpp
)

target_link_libraries(server PRIVATE Threads::Threads)

# Compiler warnings — treat warnings as errors for production quality
target_compile_options(server PRIVATE -Wall -Wextra -Wpedantic)

# AddressSanitizer build (cmake -DENABLE_ASAN=ON ..)
option(ENABLE_ASAN "Enable AddressSanitizer for memory safety testing" OFF)
if(ENABLE_ASAN)
    message(STATUS "AddressSanitizer ENABLED")
    target_compile_options(server PRIVATE -fsanitize=address -fno-omit-frame-pointer -g)
    target_link_options(server PRIVATE -fsanitize=address)
endif()
