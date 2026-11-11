cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(lib_jpeg_tests)

add_subdirectory(unit)
add_subdirectory(integration)
