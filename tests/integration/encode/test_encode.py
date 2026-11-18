# Copyright 2026 XMOS LIMITED.
# This Software is subject to the terms of the XMOS Public Licence: Version 1.
"""
JPEG encode integration test.

Flow:
  sample.jpg --resize--> reference.png --to int8 RGB--> input.bin
  input.bin --xsim test_encode.xe--> output.jpg
  compare(reference.png, output.jpg) -> PSNR and SSIM >= thresholds
"""

import shutil
import subprocess
import tempfile
import os
from pathlib import Path
import pytest

import numpy as np
from PIL import Image
from skimage.metrics import peak_signal_noise_ratio, structural_similarity

CWD = Path(__file__).parent.resolve()
REPO_ROOT = CWD.parents[2]
BINARY_XE = CWD / "bin" / "test_encode.xe"
BINARY_NATIVE = CWD / "bin" / "test_encode"  # built with -DBUILD_NATIVE=ON (Linux)
DATA_DIR = CWD / "data"

#TODO this is harcoded, glob a shared foler in projects //
# SAMPLE_IMG = REPO_ROOT / "examples" / "app_decode" / "xmos-sw-ip.jpg"
LIB_JPEG_TEST_PATH_STR = os.getenv("LIB_JPEG_TEST_PATH")
LIB_JPEG_TEST_PATH = Path(LIB_JPEG_TEST_PATH_STR).resolve() if LIB_JPEG_TEST_PATH_STR else CWD.parent / "data"
SAMPLE_IMGS = LIB_JPEG_TEST_PATH.rglob('*.jpg')


WIDTH, HEIGHT = 160, 160
IN_COLS = 80  # lib_jpeg default chunk width
assert WIDTH % IN_COLS == 0 and HEIGHT % 16 == 0, "WIDTH must be a multiple of IN_COLS, HEIGHT of 16"

# lib_jpeg uses fixed Q50 tables (sample image: ~26.7 dB, SSIM ~0.77)
MIN_PSNR_DB = 25.0
MIN_SSIM = 0.70


def run_encode(sample_img,native=False):
    # 0. Fresh data folder
    shutil.rmtree(DATA_DIR, ignore_errors=True)
    DATA_DIR.mkdir()
    tmp_dir = Path(tempfile.mkdtemp(prefix="test_encode_", dir=DATA_DIR))

    # 1. Resize the sample image, this is the reference to compare against
    sample_img = Image.open(sample_img)
    ref_img = sample_img.convert("RGB").resize((WIDTH, HEIGHT))
    ref_img.save(tmp_dir / "reference.png")
    ref = np.asarray(ref_img)

    # 2. Convert to int8 RGB (pixel - 128), this is the xsim input
    input_bin = tmp_dir / "input.bin"
    (ref.astype(np.int16) - 128).astype(np.int8).tofile(input_bin)

    # 3. Encode, on xsim or natively on the host
    output_jpg = tmp_dir / "output.jpg"
    args = [str(WIDTH), str(HEIGHT), str(input_bin), str(output_jpg)]
    cmd = [str(BINARY_NATIVE), *args] if native else ["xsim", "--args", str(BINARY_XE), *args]
    subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, check=True, cwd=CWD)

    # 4. Compute metrics
    out_img = Image.open(output_jpg)
    out = np.asarray(out_img.convert("RGB"))
    psnr = peak_signal_noise_ratio(ref, out, data_range=255)
    ssim = structural_similarity(ref, out, channel_axis=2, data_range=255)

    # 5. Report
    print(f"Format: {out_img.format}")
    print(f"Size:   {out_img.size[0]}x{out_img.size[1]}")
    print(f"PSNR:   {psnr:.2f} dB (min {MIN_PSNR_DB} dB)")
    print(f"SSIM:   {ssim:.4f} (min {MIN_SSIM})")

    # 6. Check
    assert out_img.format == "JPEG", f"Output format is {out_img.format}, expected JPEG"
    assert out_img.size == (WIDTH, HEIGHT), f"Output size {out_img.size} != {(WIDTH, HEIGHT)}"
    assert psnr >= MIN_PSNR_DB, f"PSNR {psnr:.2f} dB < {MIN_PSNR_DB} dB"
    assert ssim >= MIN_SSIM, f"SSIM {ssim:.4f} < {MIN_SSIM}"

@pytest.mark.parametrize("sample_img",SAMPLE_IMGS)
def test_encode(sample_img,pytestconfig):
    # --native comes from tests/conftest.py, False when that conftest is not loaded
    run_encode(sample_img,native=pytestconfig.getoption("--native", default=False))


if __name__ == "__main__":
    for sample_img in SAMPLE_IMGS:
        run_encode(sample_img,native=False)
