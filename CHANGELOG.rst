lib_jpeg change log
===================

UNRELEASED
----------
* TODO: Squash changelog for initial release
* FIXED:    Wrong chrominance AC Huffman code (run 15, size 2) that corrupted the encoded image
* FIXED:    Encoder bitstream buffer overflow on worst-case images (JPEG_BITSTREAM_WORDS 256 -> 1024)
* CHANGED:  Request dual issue explicitly on xs3a so application flags cannot make the library single issue
* CHANGED:  Build the JPEG decoder (``tjpgd_wrapper.c``) at ``-O3``

v1.0.0
------

* ADDED:    TJpgDec-backed baseline JPEG decode API
* ADDED:    ``app_xs3_decode_file`` example that reads JPEG input and writes BMP output
* ADDED:    Optional ``jpeg_conf.h`` configuration support
* CHANGED:  Renamed encode API types/functions with explicit ``jpeg_encode`` naming
* CHANGED:  Renamed encode examples to include ``encode`` in their names

v1.0.0-alpha.2
--------------

* ADDED:    x86/x64 portability with reference C implementations
* ADDED:    ``app_x86_encode`` example for native host testing
* ADDED:    ``app_xs3_encode_sram`` example for SRAM-only builds
* ADDED:    Unity-based unit tests for DCT and RGB2YCbCr functions
- Unified Python tools (generate_test_data.py, validate_jpeg.py, compare_implementations.py)
- Simplified API: single ``jpeg_encode()`` function handles all colorspaces

v1.0.0-alpha.1
--------------

* Initial release
- VPU-accelerated JPEG encoding for XCORE-AI
- DDR memory support
- RGB and YCbCr input support

