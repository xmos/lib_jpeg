:orphan:

########################
Encoder time breakdown
########################

Where the encoder spends its time, to remember what is slow.

**Setup:** xcore.ai (XS3), XTC 15.3.1, ``xsim --gprof`` + ``xgprof``, 160x128 RGB image,
one thread (120 MIPS), library built with ``-O3``, ``tests/integration/encode`` binary. Times are for the whole run,
file I/O is the test reading its input and is not part of the library.

*************
Per stage
*************

.. list-table::
   :header-rows: 1
   :widths: 30 46 12 12

   * - Stage
     - Functions
     - %
     - ms
   * - Huffman coding
     - ``block_enc``, ``add_element``, ``update_bitstream``
     - 38.2
     - 6.3
   * - Quantise, zigzag, block crop (C)
     - ``block_quant_int16_mul``, ``block_zigzag``, ``Y_crop``, ``chroma_downsample_420``
       (inlined into ``jpeg_encode_stream_subimage``)
     - 40.7
     - 6.7
   * - RGB to YCbCr (VPU)
     - ``jpeg_rgb2ycbcr_xs3``
     - 8.6
     - 1.4
   * - DCT 8x8 (VPU)
     - ``dct8x8_stageA_xs3_asm``, ``dct8x8_stageB_xs3_asm``
     - 6.6
     - 1.1
   * - File I/O (test only)
     - ``fread``, ``__srefill``, ``__sread``, ...
     - 5.0
     - 0.8
   * - **Total**
     -
     - 100
     - **16.4**

**********
Notes
**********

* About 80 % of the time is plain C: Huffman coding and the quantise / zigzag / crop loops.
  The VPU stages (colour conversion, DCT) are already cheap, ~15 %.
* Quantisation is **not** on the VPU yet, it is a scalar loop of 64 multiplies per block.
* Encoding cost is ~90 instructions per pixel, so time scales with pixel count:
  roughly 15.6 ms for 160x128, 4 x that for 320x240.

Ideas, not done yet:

* Huffman: stop at the last non-zero coefficient instead of scanning all 63,
  write whole words when no ``0xFF`` byte needs stuffing.
* Merge quantise and zigzag into one pass, or move quantisation to the VPU.
* Encode chunks on several threads: restart markers make chunks independent
  (needs per-thread work buffers, see the thread-safety known issue).
