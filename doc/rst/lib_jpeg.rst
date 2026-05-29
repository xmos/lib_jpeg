########################################
lib_jpeg: JPEG Encoder & Decoder Library
########################################

************
Introduction
************

``lib_jpeg`` is a lightweight JPEG encoder library optimized for XMOS xcore devices.
It provides efficient baseline JPEG encoding with 4:2:0 chroma subsampling and quality
factor Q50, leveraging the xcore VPU for accelerated DCT and quantization operations.

**Key Features:**

- Baseline JPEG encoding (ISO/IEC 10918-1)
- 4:2:0 YCbCr chroma subsampling
- VPU-accelerated DCT and quantization on XCORE
- Architecture-agnostic: runs on XCORE or x86/x64 hosts
- Support for RGB and YCbCr input formats
- Streaming encoder for memory-efficient processing
- DDR and SRAM memory support

**Performance (160×128 RGB image on XCORE-AI):**

- Encoding time: ~16 ms
- Output size: ~4 KB (compression ratio ~15:1)
- PSNR: 32 dB (vs reference Q50 encoder)
- SRAM usage: ~26 KB

*****
Usage
*****

``lib_jpeg`` is intended to be used with `XCommon CMake <https://www.xmos.com/file/xcommon-cmake-documentation/?version=latest>`_,
the XMOS application build and dependency management system.

To use this library in an application, include ``lib_jpeg`` in the application's ``APP_DEPENDENT_MODULES`` list in
``CMakeLists.txt``:

.. code-block:: cmake

    set(APP_DEPENDENT_MODULES "lib_jpeg")

All ``lib_jpeg`` functions can be accessed via the ``jpeg.h`` header file:

.. code-block:: c

    #include "jpeg.h"

***
API
***

The encoder uses a simple three-function API:

Initialization
==============

.. code-block:: c

    void jpeg_encode_start(jpeg_encode_t* enc, void* dst,
                           uint16_t height, uint16_t width, uint16_t channels,
                           enum Colorspace colorspace);

Initialize the encoder and write JPEG headers.

**Parameters:**

- ``enc``: Encoder state structure (must be 8-byte aligned with ``DWORD_ALIGNED``)
- ``dst``: Output buffer for JPEG data
- ``height``: Image height (must be multiple of 16)
- ``width``: Image width (must be multiple of 16)
- ``channels``: Number of channels (must be 3)
- ``colorspace``: Input format (``RGB`` or ``YCbCr``)

Encoding
========

.. code-block:: c

    void jpeg_encode(jpeg_encode_t* enc, const int8_t* src);

Encode the image data. For RGB input, performs RGB-to-YCbCr conversion internally.

**Parameters:**

- ``enc``: Encoder state (initialized by ``jpeg_encode_start``)
- ``src``: Source image data (row-major, interleaved channels)

Finalization
============

.. code-block:: c

    size_t jpeg_encode_finish(jpeg_encode_t* enc);

Flush remaining data and write JPEG footer.

**Returns:** Total size of the JPEG output in bytes.

Buffer Sizing
=============

Use these macros to allocate output buffers:

.. code-block:: c

    // Conservative estimate (safe for natural images)
    #define JPEG_OUTPUT_SIZE_SAFE(w, h, c)  ((w * h * c / 4) + 620)

    // Worst case (for pathological images)
    #define JPEG_OUTPUT_SIZE_MAX(w, h, c)   ((w * h * c) + 620)

*************
Example Usage
*************

.. code-block:: c

    #include "jpeg.h"

    #define WIDTH   160
    #define HEIGHT  128
    #define CHANS   3

    // Allocate output buffer
    uint8_t jpeg_out[JPEG_OUTPUT_SIZE_SAFE(WIDTH, HEIGHT, CHANS)];

    // Encoder state (must be 8-byte aligned)
    jpeg_encode_t enc DWORD_ALIGNED;

    // Encode RGB image
    jpeg_encode_start(&enc, jpeg_out, HEIGHT, WIDTH, CHANS, RGB);
    jpeg_encode(&enc, image_data);
    size_t size = jpeg_encode_finish(&enc);

    // Write to file
    FILE* f = fopen("output.jpg", "wb");
    fwrite(jpeg_out, 1, size, f);
    fclose(f);

********************
Example Applications
********************

Three example applications demonstrate different use cases:

app_xs3_encode_sram (XCORE, SRAM)
=================================

Encodes an image stored in SRAM memory. Best for small images or when DDR is unavailable.

**Build and run:**

.. code-block:: bash

    cd lib_jpeg/python
    python generate_test_data.py --target sram

    cd ../examples/app_xs3_encode_sram
    cmake -G Ninja -B build
    ninja -C build
    xrun --xscope bin/app_xs3_encode_sram.xe

Output is written to ``test.jpg`` via xscope file I/O.

app_xs3_encode_ddr (XCORE, DDR)
===============================

Encodes an image stored in external DDR memory. Use for larger images.

**Build and run:**

.. code-block:: bash

    cd lib_jpeg/python
    python generate_test_data.py --target ddr

    cd ../examples/app_xs3_encode_ddr
    cmake -G Ninja -B build
    ninja -C build
    xrun --xscope bin/app_xs3_encode_ddr.xe

app_x86_encode (Native x86/x64)
===============================

Runs the JPEG encoder on a host PC using reference C implementations.
Useful for testing without XCORE hardware.

**Build and run (Windows with MinGW/GCC):**

.. code-block:: bash

    cd lib_jpeg/python
    python generate_test_data.py --target x86

    cd ../examples/app_x86_encode
    cmake -G Ninja -B build
    ninja -C build
    bin\app_x86_encode.exe

**Build and run (Linux/macOS):**

.. code-block:: bash

    cmake -G Ninja -B build
    ninja -C build
    ./bin/app_x86_encode

Output is written to ``test_x86.jpg``.

****************
x86 Portability
****************

``lib_jpeg`` is designed to be architecture-agnostic. The library automatically
selects the appropriate implementation based on the target:

- **XCORE (XS3A):** Uses VPU-accelerated assembly for DCT and quantization
- **x86/x64:** Uses reference C implementations

The selection is made at compile time using the ``__XS3A__`` preprocessor macro:

.. code-block:: c

    #if defined(__XS3A__)
        // XCORE VPU implementation
        #include "asm/dct8x8.h"
    #else
        // Reference C implementation
        #include "asm/ref/dct8x8_ref.h"
    #endif

Reference Implementations
=========================

The following reference implementations are provided in ``src/asm/ref/``:

- ``dct8x8_ref.c`` - DCT stage A and stage B (16-bit)
- ``streaming_rgb2ycbcr_ref.c`` - RGB to YCbCr conversion
- ``vect_s16_dot_ref.c`` - Vector dot product

These produce identical output to the VPU versions within rounding tolerance.

**Quality comparison (160×128 test image):**

.. table::
   :widths: auto

   ===============  ========  ==========  ========
   Implementation   Size      PSNR        SSIM
   ===============  ========  ==========  ========
   PIL Q50 (ref)    4135 B    ∞           1.0000
   XCORE (VPU)      4166 B    32.13 dB    0.9659
   x86 (C ref)      4145 B    31.84 dB    0.9647
   ===============  ========  ==========  ========

***********
Unit Tests
***********

The library includes Unity-based unit tests for the reference implementations.

Running Tests on XCORE
======================

.. code-block:: bash

    cd lib_jpeg/tests/unit
    cmake -G Ninja -B build
    ninja -C build
    xsim bin/unit.xe

Running Tests with pytest
=========================

.. code-block:: bash

    cd lib_jpeg/tests
    pip install -r requirements.txt
    python -m pytest unit.py -v

Test Coverage
=============

The ``unit`` test suite covers:

- DCT stage A (8x8 block transform, 10-bit shift)
- DCT stage B 16-bit (matrix multiply with transpose, 20-bit shift)
- RGB to YCbCr conversion (ITU-R BT.601 coefficients)
- Edge cases (zero input, max values, min values)

*************
Python Tools
*************

Python utilities are provided in the ``python/`` directory:

generate_test_data.py
=====================

Generates C header files with embedded image data for the example applications.

.. code-block:: bash

    # Generate for app_xs3_encode_sram (default)
    python generate_test_data.py

    # Generate for app_xs3_encode_ddr
    python generate_test_data.py --target ddr

    # Generate for app_x86_encode
    python generate_test_data.py --target x86

    # Use YCbCr colorspace (skips RGB->YCbCr in encoder)
    python generate_test_data.py --colorspace ycbcr

    # Custom dimensions
    python generate_test_data.py --width 320 --height 240

validate_jpeg.py
================

Validates JPEG output and displays metrics.

.. code-block:: bash

    # Validate app_xs3_encode_sram output (default)
    python validate_jpeg.py

    # Validate app_xs3_encode_ddr output
    python validate_jpeg.py --target ddr

    # Validate app_x86_encode output
    python validate_jpeg.py --target x86

    # Display images side-by-side
    python validate_jpeg.py --show

compare_implementations.py
==========================

Compares JPEG outputs from different implementations (PIL reference, XCORE, x86).

.. code-block:: bash

    # Compare using app_xs3_encode_sram (default)
    python compare_implementations.py

    # Compare using app_xs3_encode_ddr
    python compare_implementations.py --target ddr

    # Display images side-by-side
    python compare_implementations.py --show

    # Save comparison image
    python compare_implementations.py --save

**Dependencies:**

.. code-block:: bash

    pip install pillow numpy scikit-image matplotlib

***********
Constraints
***********

- Image dimensions must be multiples of 16
- Input must be 3-channel (RGB or YCbCr)
- Quality fixed at Q50 (ISO standard quantization tables)
- 4:2:0 chroma subsampling only

*************
API Reference
*************

Types
=====

``jpeg_encode_t``
    Encoder state structure. Must be declared with ``DWORD_ALIGNED`` attribute.

``enum Colorspace``
    Input colorspace: ``RGB``, ``BGR``, ``YCbCr``, ``YUV``, ``GRAY``, etc.

Functions
=========

``jpeg_encode_start()``
    Initialize encoder and write JPEG headers.

``jpeg_encode()``
    Encode image data.

``jpeg_encode_finish()``
    Finalize JPEG and return output size.

Macros
======

``JPEG_OUTPUT_SIZE_SAFE(w, h, c)``
    Conservative buffer size estimate.

``JPEG_OUTPUT_SIZE_MAX(w, h, c)``
    Worst-case buffer size.

``DWORD_ALIGNED``
    8-byte alignment attribute for encoder state.

``WORD_ALIGNED``
    4-byte alignment attribute.

**********
Changelog
**********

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
