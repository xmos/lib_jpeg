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

set(LIB_DEPENDENT_MODULES "")

set(LIB_OPTIONAL_HEADERS jpeg_conf.h)

set(LIB_COMPILER_FLAGS -Os
                       -g)

set(LIB_COMPILER_FLAGS_tjpgd_wrapper.c ${LIB_COMPILER_FLAGS}
                                       -Wno-xcore-fptrgroup)

XMOS_REGISTER_MODULE()
