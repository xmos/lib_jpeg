cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(app_xs3_encode_ddr)

# root
set(XMOS_SANDBOX_DIR ${CMAKE_SOURCE_DIR}/../../..)

# target
set(APP_HW_TARGET XK-EVK-XU316)
set(APP_INCLUDES src)

set(APP_COMPILER_FLAGS
  -O3
  -g
  -report
  -Wall
  -fxscope
  -mcmodel=large
  -Wno-missing-braces
)

set(APP_DEPENDENT_MODULES "lib_jpeg")
set(APP_XSCOPE_SRCS config.xscope)
XMOS_REGISTER_APP()
