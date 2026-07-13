lib_template change log
=======================

UNRELEASED
==========

* ADDED:    TJpgDec-backed baseline JPEG decode API
* ADDED:    ``app_xs3_decode_file`` example that reads JPEG input and writes BMP output
* ADDED:    Optional ``jpeg_conf.h`` configuration support
* CHANGED:  Renamed encode API types/functions with explicit ``jpeg_encode`` naming
* CHANGED:  Renamed encode examples to include ``encode`` in their names

v1.1.0
======

- Added x86/x64 portability with reference C implementations
- Added ``app_x86_encode`` example for native host testing
- Added ``app_xs3_encode_sram`` example for SRAM-only builds
- Unified Python tools (generate_test_data.py, validate_jpeg.py, compare_implementations.py)
- Added Unity-based unit tests for DCT and RGB2YCbCr functions
- Simplified API: single ``jpeg_encode()`` function handles all colorspaces

v1.0.0
======

- Initial release
- VPU-accelerated JPEG encoding for XCORE-AI
- DDR memory support
- RGB and YCbCr input support

