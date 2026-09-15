cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(app_encode_sram)

# Setup sandbox
set(XMOS_SANDBOX_DIR        ${CMAKE_SOURCE_DIR}/../../..)
set(APP_INCLUDES src)
set(APP_DEPENDENT_MODULES   "lib_jpeg")

# Compiler flags common to all build targets
set(APP_COMPILER_FLAGS  -g
                        -report
                        -Wall
                        -Wno-missing-braces
)

# Target configuration
set(SUPPORTED_TARGETS "XK-EVK-XU316;XK-EVK-XU416")
if(NOT DEFINED APP_HW_TARGET AND NOT BUILD_NATIVE)
    set(APP_HW_TARGET XK-EVK-XU316)
endif()

# Target specific configuration
if(APP_HW_TARGET STREQUAL "XK-EVK-XU316")
    set(APP_COMPILER_FLAGS  ${APP_COMPILER_FLAGS}
                            -O3
                            -fxscope
    )
    set(APP_XSCOPE_SRCS config.xscope)

elseif(APP_HW_TARGET STREQUAL "XK-EVK-XU416")
    set(APP_COMPILER_FLAGS  ${APP_COMPILER_FLAGS}
                            -Os
    )

#elseif(BUILD_NATIVE)
endif()

if(NOT BUILD_NATIVE AND NOT APP_HW_TARGET IN_LIST SUPPORTED_TARGETS)
    message(FATAL_ERROR "Unsupported target ${APP_HW_TARGET}.")
endif()

XMOS_REGISTER_APP()
