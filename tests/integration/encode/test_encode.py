# Copyright 2026 XMOS LIMITED.
# This Software is subject to the terms of the XMOS Public Licence: Version 1.
"""
JPEG encode integration test, full and streaming mode.

Flow:
  sample.jpg --resize--> reference.png --to int8 RGB--> input.bin
  input.bin --xsim test_encode.xe <mode>--> output.jpg
  compare(reference.png, output.jpg) -> PSNR and SSIM >= thresholds
"""

import shutil
import subprocess
from pathlib import Path

import numpy as np
import pytest
from PIL import Image
from skimage.metrics import peak_signal_noise_ratio, structural_similarity

CWD = Path(__file__).parent.resolve()
REPO_ROOT = CWD.parents[2]
BINARY_XE = CWD / "bin" / "test_encode.xe"
BINARY_NATIVE = CWD / "bin" / "test_encode"  # built with -DBUILD_NATIVE=ON (Linux)
DATA_DIR = CWD / "data"

#TODO this is harcoded, glob a shared foler in projects //
SAMPLE_IMG = REPO_ROOT / "examples" / "app_decode" / "xmos-sw-ip.jpg"

# (mode, width, height), sizes multiples of 16.
# full holds the whole image in memory, so the biggest size is stream only.
CASES = [
    ("full", 160, 128),
    ("stream", 160, 128),
    ("full", 224, 224),
    ("stream", 224, 224),
    ("stream", 320, 320),
]

# lib_jpeg uses fixed Q50 tables (sample image: ~26.7 dB, SSIM ~0.77 at 160x128)
MIN_PSNR_DB = 25.0
MIN_SSIM = 0.70


def run_encode(mode="full", width=160, height=128, native=False):
    assert width % 16 == 0 and height % 16 == 0, "width and height must be multiples of 16"

    # 0. Fresh output folder for this case
    out_dir = DATA_DIR / f"{mode}_{width}x{height}"
    shutil.rmtree(out_dir, ignore_errors=True)
    out_dir.mkdir(parents=True)

    # 1. Resize the sample image, this is the reference to compare against
    ref_img = Image.open(SAMPLE_IMG).convert("RGB").resize((width, height))
    ref_img.save(out_dir / "reference.png")
    ref = np.asarray(ref_img)

    # 2. Convert to int8 RGB (pixel - 128), this is the xsim input
    input_bin = out_dir / "input.bin"
    (ref.astype(np.int16) - 128).astype(np.int8).tofile(input_bin)

    # 3. Encode, on xsim or natively on the host
    output_jpg = out_dir / "output.jpg"
    args = [str(width), str(height), str(input_bin), str(output_jpg), mode]
    cmd = [str(BINARY_NATIVE), *args] if native else ["xsim", "--args", str(BINARY_XE), *args]
    subprocess.run(cmd, check=True)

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
    assert out_img.size == (width, height), f"Output size {out_img.size} != {(width, height)}"
    assert psnr >= MIN_PSNR_DB, f"PSNR {psnr:.2f} dB < {MIN_PSNR_DB} dB"
    assert ssim >= MIN_SSIM, f"SSIM {ssim:.4f} < {MIN_SSIM}"


@pytest.mark.parametrize("mode, width, height", CASES, ids=[f"{m}-{w}x{h}" for m, w, h in CASES])
def test_encode(pytestconfig, mode, width, height):
    # --native comes from tests/conftest.py, False when that conftest is not loaded
    run_encode(mode, width, height, native=pytestconfig.getoption("--native", default=False))


if __name__ == "__main__":
    run_encode(native=False)
