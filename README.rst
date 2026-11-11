:orphan:

##########################################
lib_jpeg: JPEG image encoding and decoding
##########################################

:vendor: XMOS
:version: 1.0.0
:scope: General use
:description: JPEG image encoding and decoding
:category: Vision
:keywords:
:devices: xcore.ai, xcore-400

*******
Summary
*******

``lib_jpeg`` provides baseline JPEG encoding optimized for XCORE devices and
baseline JPEG decoding based on ChaN's Tiny JPEG Decompressor (TJpgDec). The
encoder supports RGB and YCbCr input and uses the XCORE VPU where available.
The decoder accepts JPEG data from memory and writes RGB888 pixels to a caller
provided output buffer.

********
Features
********

* Baseline JPEG encoding with fixed Q50 quantization.
* RGB and YCbCr encoder input formats.
* 4:2:0 encoder chroma subsampling.
* xcore VPU accelerated DCT and colour conversion where available.
* Baseline JPEG decoding via TJpgDec.
* Memory-to-memory decoder API with caller-managed work and output buffers.
* RGB888 decoder output.
* File, SRAM and DDR example applications.
* xcore.ai decoder example that reads ``xmos-sw-ip.jpg`` and writes ``decoded.bmp``.
* Unity unit tests including decode coverage.

************
Known issues
************

* Encoder dimensions must be multiples of 16.
* The encoder is not thread safe: it uses shared static work buffers, so only one
  ``jpeg_encode()`` can run at a time.
* On vx4 (xtc) the library is built with ``-Os`` instead of ``-O3``: at ``-O3`` the
  encoder corrupts its stack. xs3 and vx4 (clang) use ``-O3``.
* Encoder input must be 3-channel RGB or YCbCr.
* Encoder output quality is fixed at Q50.
* Decoder output format is RGB888.
* The xcore.ai decode example decodes ``xmos-sw-ip.jpg`` at half scale for xcore.ai memory use.
* Progressive JPEG is not supported by the decoder.

****************
Development repo
****************

* `lib_jpeg <https://www.github.com/xmos-innovation/lib_jpeg>`_ (https://www.github.com/xmos-innovation/lib_jpeg)

**************
Required tools
**************

* XMOS XTC Tools: 15.3.1

*********************************
Required libraries (dependencies)
*********************************

* None

*************************
Related application notes
*************************

* None

*******
Support
*******

This package is supported by XMOS Ltd. Issues can be raised against the software at
`www.xmos.com/support <https://www.xmos.com/support>`_ or using GitHub `issues <https://github.com/xmos-innovation/lib_jpeg/issues>`_.
