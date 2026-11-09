cmake_minimum_required(VERSION 3.21)
include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)
project(app_encode)

# Setup sandbox
set(XMOS_SANDBOX_DIR        ${CMAKE_CURRENT_LIST_DIR}/../../..)

set(APP_COMPILER_FLAGS_SRAM
    -g
    -Wall
    -Os
)

# Target configuration
if(NOT DEFINED APP_HW_TARGET AND NOT BUILD_NATIVE)
    set(APP_HW_TARGET XK-EVK-XU316)
endif()

# DDR config is XS3 only (-mcmodel=large is an xcc option); bob (RISC-V) ignores APP_HW_TARGET
if(APP_HW_TARGET STREQUAL XK-EVK-XU316 AND NOT XMOS_IS_RV)
    set(APP_COMPILER_FLAGS_DDR
        -g
        -Wall
        -Os
        -DENABLE_DDR
        -mcmodel=large
    )
endif()

set(APP_DEPENDENT_MODULES   "lib_jpeg")
XMOS_REGISTER_APP()
