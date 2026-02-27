// Copyright 2025 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#include <stdio.h>
#include "unity_fixture.h"

#if defined(__VX4A__) || defined(__VX4B__)
// Stack annotation for Unity function with function pointer calls
#define STACKFUNCTION_STATIC(FN, BYTES) \
  asm(".resource_list_empty " #FN ", \"callees\""); \
  asm(".resource_list_empty " #FN ", \"tail_callees\""); \
  asm(".resource_list_empty " #FN ", \"parallel_callees\""); \
  asm(".resource_const " #FN ", \"stack_frame_bytes\", " #BYTES);

STACKFUNCTION_STATIC(UnityTestRunner, 512)
#endif

int main(int argc, const char* argv[])
{
    UnityGetCommandLineOptions(argc, argv);
    UnityBegin(argv[0]);

    printf("lib_jpeg Unit Tests\n");
    RUN_TEST_GROUP(dct);
    RUN_TEST_GROUP(dct_compare);
    RUN_TEST_GROUP(rgb2ycbcr);
    RUN_TEST_GROUP(ycbcr);
    return UNITY_END();
}
