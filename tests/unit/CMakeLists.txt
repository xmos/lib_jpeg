cmake_minimum_required(VERSION 3.21)

include($ENV{XMOS_CMAKE_PATH}/xcommon.cmake)

project(test_unit)

set(XMOS_SANDBOX_DIR ${CMAKE_CURRENT_LIST_DIR}/../../..)

set(APP_INCLUDES src)

set(APP_DEPENDENT_MODULES 
    lib_jpeg 
    "lib_unity(develop)"
)

XMOS_REGISTER_APP()
