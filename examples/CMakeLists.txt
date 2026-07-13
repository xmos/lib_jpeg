cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(lib_jpeg_examples)
add_subdirectory(app_xs3_encode_ddr)
add_subdirectory(app_xs3_decode_file)

