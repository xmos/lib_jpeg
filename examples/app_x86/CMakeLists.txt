# app_x86 - Host (x86/x64) build for testing reference implementations
# Uses gcc/clang instead of xcc

cmake_minimum_required(VERSION 3.14)
project(app_x86 C)

# Native build - use standard compiler
set(CMAKE_C_STANDARD 99)

# Source files from lib_jpeg (manually listed, not using xcommon)
set(LIB_JPEG_DIR ${CMAKE_CURRENT_LIST_DIR}/../../lib_jpeg)

add_executable(app_x86
    src/main.c
    ${LIB_JPEG_DIR}/src/jpeg.c
    ${LIB_JPEG_DIR}/src/jpeg_stream.c
    ${LIB_JPEG_DIR}/src/dct8_matrix_precomputed.c
)

# Glob reference implementation sources
file(GLOB REF_SOURCES ${LIB_JPEG_DIR}/src/target/ref/*.c)
target_sources(app_x86 PRIVATE ${REF_SOURCES})

target_include_directories(app_x86 PRIVATE
    src
    ${LIB_JPEG_DIR}/api
    ${LIB_JPEG_DIR}/src
    ${LIB_JPEG_DIR}/src/target/ref
)

# Compiler flags
target_compile_options(app_x86 PRIVATE
    -O3
    -Wall
    -Wextra
)

# Output to bin directory
set_target_properties(app_x86 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/bin
)
