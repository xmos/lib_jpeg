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

# -O3 on xs3 and vx4 (clang), ~13% faster than -Os.
# vx4 (xtc) stays at -Os: at -O3 the encoder corrupts its stack
# (jpeg_stream.c, even with the reference C kernels).
# See "Known issues" in README.rst.
if(APP_BUILD_ARCH STREQUAL "xs3a" OR XMOS_IS_RV)
    set(LIB_OPT_LEVEL -O3)
else()
    set(LIB_OPT_LEVEL -Os)
endif()

set(LIB_COMPILER_FLAGS ${LIB_OPT_LEVEL}
                       -g)

set(LIB_COMPILER_FLAGS_tjpgd_wrapper.c ${LIB_COMPILER_FLAGS})

XMOS_REGISTER_MODULE()

foreach(target ${APP_BUILD_TARGETS})
  if(APP_BUILD_ARCH STREQUAL "vx4b")
    target_compile_options(${target} PRIVATE -ffunction-sections -fdata-sections)
    target_link_options(${target} PRIVATE -Wl,--gc-sections)
  endif()

endforeach()
