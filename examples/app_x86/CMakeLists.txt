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
    ${LIB_JPEG_DIR}/src/asm/ref/dct8x8_ref.c
    ${LIB_JPEG_DIR}/src/asm/ref/vect_s16_dot_ref.c
    ${LIB_JPEG_DIR}/src/asm/ref/streaming_rgb2ycbcr_ref.c
)

target_include_directories(app_x86 PRIVATE
    src
    ${LIB_JPEG_DIR}/api
    ${LIB_JPEG_DIR}/src
)

# Compiler flags
target_compile_options(app_x86 PRIVATE
    -O2
    -Wall
    -Wextra
)

# Output to bin directory
set_target_properties(app_x86 PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/bin
)
