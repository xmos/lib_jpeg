cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(test_encode)

# Setup sandbox
set(XMOS_SANDBOX_DIR ${CMAKE_CURRENT_LIST_DIR}/../../../..)
set(APP_INCLUDES src)
set(APP_DEPENDENT_MODULES "lib_jpeg")

# Compiler flags common to all build targets
set(APP_COMPILER_FLAGS  -g
                        -Wall
                        -O3
)

# Allow passing argv through "xsim --args" (not needed for native builds)
if(XMOS_IS_RV)
    list(APPEND APP_COMPILER_FLAGS -Wl,--defsym,_cmdline_buffer_bytes=1024)
elseif(NOT BUILD_NATIVE)
    list(APPEND APP_COMPILER_FLAGS -fcmdline-buffer-bytes=1024)
endif()

# Target configuration
if(NOT DEFINED APP_HW_TARGET AND NOT BUILD_NATIVE)
    set(APP_HW_TARGET XK-EVK-XU316)
endif()

XMOS_REGISTER_APP()
