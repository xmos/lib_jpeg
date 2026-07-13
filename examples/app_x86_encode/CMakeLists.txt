cmake_minimum_required(VERSION 3.21)
set(BUILD_NATIVE ON)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(app_x86_encode)

# root
set(XMOS_SANDBOX_DIR ${CMAKE_SOURCE_DIR}/../../..)

set(APP_COMPILER_FLAGS
  -Os
  -g
  -Wall
  -Wno-missing-braces
)

set(APP_DEPENDENT_MODULES "lib_jpeg")
XMOS_REGISTER_APP()
