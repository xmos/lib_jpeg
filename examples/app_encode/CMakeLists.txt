cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(app_encode)

# Setup sandbox
set(XMOS_SANDBOX_DIR        ${CMAKE_SOURCE_DIR}/../../..)
set(APP_INCLUDES src)
set(APP_DEPENDENT_MODULES   "lib_jpeg")

# Compiler flags common to all build targets
set(APP_COMPILER_FLAGS
    -g
    -Wall
    -Os
)

# Flags Required for DDR example
# -DMEMORY_TYPE_DDR
# -mcmodel=large

# Target configuration
if(NOT DEFINED APP_HW_TARGET)
    set(APP_HW_TARGET XK-EVK-XU316)
endif()

XMOS_REGISTER_APP()
