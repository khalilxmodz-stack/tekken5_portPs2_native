cmake_minimum_required(VERSION 3.22.1)
project(portcore LANGUAGES CXX)
add_library(portcore SHARED
    portcore.cpp
    r5900_decode.cpp
    ee_cpu.cpp
    ps2_memory.cpp
    ps2_loader.cpp
    ps2_dma_sif.cpp
    ps2_gs.cpp
    ps2_system.cpp
    iso9660.cpp
)
target_compile_features(portcore PRIVATE cxx_std_17)
target_compile_options(portcore PRIVATE -Wall -Wextra -Wpedantic)
