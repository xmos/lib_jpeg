// Copyright 2025-2026 XMOS LIMITED.
// This Software is subject to the terms of the XMOS Public Licence: Version 1.

#include <stdio.h>
#include "unity_fixture.h"

int main(int argc, const char* argv[])
{
    UnityGetCommandLineOptions(argc, argv);
    UnityBegin(argv[0]);

    printf("lib_jpeg Unit Tests\n");
    RUN_TEST_GROUP(decode);
    RUN_TEST_GROUP(dct);
    RUN_TEST_GROUP(dct_compare);
    RUN_TEST_GROUP(huffman);
    RUN_TEST_GROUP(rgb2ycbcr);
    RUN_TEST_GROUP(ycbcr);
    return UNITY_END();
}
