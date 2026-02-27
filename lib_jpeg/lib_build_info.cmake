set(LIB_NAME lib_jpeg)
set(LIB_VERSION 1.0.0)
set(LIB_INCLUDES api src src/target src/target/ref)

set(LIB_DEPENDENT_MODULES "")

set(LIB_OPTIONAL_HEADERS "")

set(LIB_COMPILER_FLAGS -O3
                       -g)

XMOS_REGISTER_MODULE()
