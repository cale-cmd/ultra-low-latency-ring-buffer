cmake_minimum_required(VERSION 3.10)
project(hft_ring_buffer VERSION 1.0 LANGUAGES CXX)

# Set C++17 standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Set optimization flags
if(MSVC)
    add_compile_options(/O2)
else()
    add_compile_options(-O3 -march=native)
endif()

# List all your source files (simple approach)
set(SOURCES
    src/ring_buffer.cpp
    src/benchmarks.cpp
    src/benchmarks_main.cpp
    src/platform/memory.cpp
    src/platform/timing.cpp
    src/platform/threading.cpp
)

# Create the executable
add_executable(benchmark ${SOURCES})

# Set include directories so headers can be found
target_include_directories(benchmark PRIVATE 
    src/
    src/platform/
)

# Link Windows multimedia library on Windows
if(WIN32)
    target_link_libraries(benchmark winmm)
endif()

# Set output directory
set_target_properties(benchmark PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

# Enable warnings
if(MSVC)
    target_compile_options(benchmark PRIVATE /W4)
else()
    target_compile_options(benchmark PRIVATE -Wall -Wextra)
endif()

message(STATUS "C++ Compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")
