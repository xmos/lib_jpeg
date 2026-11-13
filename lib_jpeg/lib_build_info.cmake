set(LIB_NAME lib_jpeg)
set(LIB_VERSION 1.0.0)
set(LIB_INCLUDES
    api
    src
    ../third_party/TJpgDec/src
    )
# should depend on  "lib_xcore_math" see https://github.com/xmos/lib_jpeg/issues/3
set(LIB_DEPENDENT_MODULES "")

set(LIB_OPTIONAL_HEADERS jpeg_conf.h)

set(LIB_COMPILER_FLAGS -Os
                       -g)

if(APP_BUILD_ARCH STREQUAL "xs3a")
    list(APPEND LIB_COMPILER_FLAGS -mdual-issue)
endif()

set(LIB_COMPILER_FLAGS_tjpgd_wrapper.c ${LIB_COMPILER_FLAGS} -O3)

XMOS_REGISTER_MODULE()

foreach(target ${APP_BUILD_TARGETS})
  if(APP_BUILD_ARCH STREQUAL "vx4b")
    target_compile_options(${target} PRIVATE -ffunction-sections -fdata-sections)
    target_link_options(${target} PRIVATE -Wl,--gc-sections)
  endif()

endforeach()
