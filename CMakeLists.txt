cmake_minimum_required(VERSION 3.16)
project(ppir_median_filter LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(BUILD_MPI "Build MPI backend" OFF)
option(BUILD_CUDA "Build CUDA backend" OFF)
option(BUILD_OPENCL "Build OpenCL backend" OFF)

add_library(core
        src/io_ppm.cpp
        src/median.cpp
        src/backends/serial.cpp
        src/backends/openmp.cpp
)

target_include_directories(core PUBLIC src)

find_package(OpenMP REQUIRED)

if(OpenMP_CXX_FOUND)
    target_compile_options(core PUBLIC -fopenmp)
    target_link_libraries(core PUBLIC -fopenmp)
    target_compile_definitions(core PUBLIC HAVE_OPENMP=1)
endif()

# --- Make the executable ---
add_executable(median src/main.cpp)

# Link OpenMP explicitly for MinGW
if(OpenMP_CXX_FOUND)
    target_compile_options(median PRIVATE -fopenmp)
    target_link_libraries(median PRIVATE -fopenmp)
endif()

target_link_libraries(median PRIVATE core)

if(BUILD_MPI)
    message(STATUS "MPI backend will be added in future iterations.")
endif()
if(BUILD_CUDA)
    message(STATUS "CUDA backend will be added in future iterations.")
endif()
if(BUILD_OPENCL)
    message(STATUS "OpenCL backend will be added in future iterations.")
endif()
