cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(app_vx4_encode_sram)

# root
set(XMOS_SANDBOX_DIR ${CMAKE_SOURCE_DIR}/../../..)

# target - VX4A
set(APP_HW_TARGET XK-EVK-XU416)
set(APP_INCLUDES src)

set(APP_COMPILER_FLAGS
  -Os
  -g
  -report
  -Wall
  -Wno-missing-braces
)

set(APP_DEPENDENT_MODULES "lib_jpeg")
XMOS_REGISTER_APP()
