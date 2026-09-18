set(LIB_NAME lib_jpeg)
set(LIB_VERSION 1.0.0)
set(LIB_INCLUDES
    api
    src
    ../third_party/TJpgDec/src
    src/target
        src/target/vx4
        src/target/xs3
        src/target/x86
        src/target/ref
    )
# should depend on  "lib_xcore_math" see https://github.com/xmos/lib_jpeg/issues/3
set(LIB_DEPENDENT_MODULES "")

set(LIB_OPTIONAL_HEADERS jpeg_conf.h)

set(LIB_COMPILER_FLAGS -Os
                       -g)

set(LIB_COMPILER_FLAGS_tjpgd_wrapper.c ${LIB_COMPILER_FLAGS})

XMOS_REGISTER_MODULE()

foreach(target ${APP_BUILD_TARGETS})
  if(APP_BUILD_ARCH STREQUAL "vx4b")
    target_compile_options(${target} PRIVATE -ffunction-sections -fdata-sections)
    target_link_options(${target} PRIVATE -Wl,--gc-sections)
  endif()

endforeach()
