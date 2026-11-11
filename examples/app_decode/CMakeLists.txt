cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(app_decode)

# Setup sandbox
set(XMOS_SANDBOX_DIR        ${CMAKE_CURRENT_LIST_DIR}/../../..)

# Compiler flags common to all build targets
set(APP_COMPILER_FLAGS
    -g
    -Wall
    -Os
)

# Target configuration
if(NOT DEFINED APP_HW_TARGET AND NOT BUILD_NATIVE)
    set(APP_HW_TARGET XK-EVK-XU316)
endif()

set(APP_DEPENDENT_MODULES   "lib_jpeg")
XMOS_REGISTER_APP()
