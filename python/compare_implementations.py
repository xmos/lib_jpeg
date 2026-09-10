#!/usr/bin/env python3
# Copyright 2025-2026 XMOS LIMITED.
# This Software is subject to the terms of the XMOS Public Licence: Version 1.
"""
Compare JPEG encoder implementations.

Compares outputs from different lib_jpeg builds:
  - PIL Q50:  Reference encoder (Python's libjpeg)
  - XCORE:    VPU-accelerated encoder (app_xs3_encode_ddr or app_xs3_encode_sram)
  - x86:      C reference implementation (app_x86_encode)

Displays PSNR, SSIM, and MAE metrics to assess quality.

Usage:
  python compare_implementations.py                   # Default: use app_xs3_encode_sram
  python compare_implementations.py --target ddr      # Use app_xs3_encode_ddr
  python compare_implementations.py --show            # Display images
  python compare_implementations.py --save            # Save comparison image
"""

import argparse
from pathlib import Path
from PIL import Image
import numpy as np
import io

# Target dimensions (must match encoder settings)
TARGET_WIDTH = 160
TARGET_HEIGHT = 128
JPEG_QUALITY = 50


def compute_psnr(img1, img2):
    """Compute PSNR between two images (numpy arrays)."""
    mse = np.mean((img1.astype(float) - img2.astype(float)) ** 2)
    if mse == 0:
        return float('inf')
    return 10 * np.log10(255.0 ** 2 / mse)


def compute_ssim(img1, img2):
    """Compute SSIM between two images (numpy arrays)."""
    try:
        from skimage.metrics import structural_similarity as ssim
        return ssim(img1, img2, channel_axis=2, data_range=255)
    except ImportError:
        print("WARNING: scikit-image not installed, SSIM unavailable")
        return 0.0


def create_reference_q50(input_path, width, height, quality=50):
    """Create a Q50 JPEG reference from input image using PIL."""
    img = Image.open(input_path).convert("RGB")
    img = img.resize((width, height))
    
    # Encode as JPEG at specified quality, then decode
    buffer = io.BytesIO()
    img.save(buffer, format='JPEG', quality=quality)
    buffer.seek(0)
    return Image.open(buffer).convert("RGB"), len(buffer.getvalue())


def load_and_verify(path, name):
    """Load image and verify it's valid."""
    if not path.exists():
        return None, None
    
    try:
        img = Image.open(path).convert("RGB")
        size = path.stat().st_size
        return img, size
    except Exception as e:
        print(f"  {name}: ERROR - {e}")
        return None, None


def print_comparison_table(results):
    """Print a nicely formatted comparison table."""
    print("\n" + "=" * 70)
    print(f"{'Implementation':<15} {'Size':>8} {'PSNR':>10} {'SSIM':>10} {'MAE':>10}")
    print("=" * 70)
    
    for name, data in results.items():
        if data is None:
            print(f"{name:<15} {'N/A':>8} {'N/A':>10} {'N/A':>10} {'N/A':>10}")
        else:
            size_str = f"{data['size']} B"
            psnr_str = f"{data['psnr']:.2f} dB" if data['psnr'] != float('inf') else "inf"
            ssim_str = f"{data['ssim']:.4f}"
            mae_str = f"{data['mae']:.2f}"
            print(f"{name:<15} {size_str:>8} {psnr_str:>10} {ssim_str:>10} {mae_str:>10}")
    
    print("=" * 70)


def display_images(input_path, ref_img, ref_size, xcore_img, xcore_data, x86_img, x86_data, save_path=None):
    """Display all images side-by-side using matplotlib."""
    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("Install matplotlib for display: pip install matplotlib")
        return
    
    fig, axes = plt.subplots(1, 4, figsize=(16, 4))
    
    # Original input (resized)
    orig = Image.open(input_path).convert("RGB").resize((TARGET_WIDTH, TARGET_HEIGHT))
    axes[0].imshow(orig)
    axes[0].set_title(f"Original\n{TARGET_WIDTH}x{TARGET_HEIGHT}")
    axes[0].axis('off')
    
    # PIL reference
    axes[1].imshow(ref_img)
    axes[1].set_title(f"PIL Q{JPEG_QUALITY}\n{ref_size} bytes")
    axes[1].axis('off')
    
    # XCORE
    if xcore_img:
        axes[2].imshow(xcore_img)
        axes[2].set_title(f"XCORE (VPU)\n{xcore_data['size']}B, PSNR={xcore_data['psnr']:.1f}")
    else:
        axes[2].text(0.5, 0.5, "Not found", ha='center', va='center', fontsize=12)
        axes[2].set_title("XCORE (VPU)\nNot found")
    axes[2].axis('off')
    
    # x86
    if x86_img:
        axes[3].imshow(x86_img)
        axes[3].set_title(f"x86 (C ref)\n{x86_data['size']}B, PSNR={x86_data['psnr']:.1f}")
    else:
        axes[3].text(0.5, 0.5, "Not found", ha='center', va='center', fontsize=12)
        axes[3].set_title("x86 (C ref)\nNot found")
    axes[3].axis('off')
    
    plt.tight_layout()
    
    if save_path:
        plt.savefig(save_path, dpi=150, bbox_inches='tight')
        print(f"\nComparison image saved to: {save_path}")
    
    plt.show()


def main():
    parser = argparse.ArgumentParser(
        description="Compare JPEG encoder implementations",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__
    )
    parser.add_argument("--target", choices=["ddr", "sram"], default="sram",
                        help="XCORE target to compare (default: sram)")
    parser.add_argument("--show", action="store_true",
                        help="Display images side-by-side")
    parser.add_argument("--save", action="store_true",
                        help="Save comparison image to python/comparison.png")
    
    args = parser.parse_args()
    
    # Determine paths
    cwd = Path(__file__).parent.resolve()
    lib_jpeg = cwd.parent
    
    if args.target == "ddr":
        xcore_folder = lib_jpeg / "examples" / "app_xs3_encode_ddr"
    else:
        xcore_folder = lib_jpeg / "examples" / "app_xs3_encode_sram"
    
    x86_folder = lib_jpeg / "examples" / "app_x86_encode"
    
    xcore_path = xcore_folder / "test.jpg"
    x86_path = x86_folder / "test_x86.jpg"
    input_path = xcore_folder / "imgs" / "input.webp"
    
    # Fallback for input image
    if not input_path.exists():
        input_path = xcore_folder / "imgs" / "input.jpg"
    if not input_path.exists():
        input_path = xcore_folder / "imgs" / "input.png"
    
    print("=" * 70)
    print("JPEG Encoder Comparison: Reference vs XCORE vs x86")
    print("=" * 70)
    
    if not input_path.exists():
        print(f"\nERROR: Input image not found in {xcore_folder / 'imgs'}/")
        print("Please ensure an input image (input.webp/jpg/png) exists.")
        return 1
    
    print(f"\nInput:  {input_path}")
    print(f"Target: {TARGET_WIDTH}x{TARGET_HEIGHT} @ Q{JPEG_QUALITY}")
    print(f"XCORE:  {xcore_path}")
    print(f"x86:    {x86_path}")
    
    # Create reference using PIL (Python's libjpeg)
    print("\n--- Creating Reference ---")
    ref_img, ref_size = create_reference_q50(input_path, TARGET_WIDTH, TARGET_HEIGHT, JPEG_QUALITY)
    ref_arr = np.array(ref_img)
    print(f"  PIL Q{JPEG_QUALITY}: {ref_img.size[0]}x{ref_img.size[1]}, {ref_size} bytes")
    
    # Load test images
    print("\n--- Loading Test Images ---")
    xcore_img, xcore_size = load_and_verify(xcore_path, "XCORE (VPU)")
    x86_img, x86_size = load_and_verify(x86_path, "x86 (C ref)")
    
    if xcore_img:
        print(f"  XCORE: {xcore_img.size[0]}x{xcore_img.size[1]}, {xcore_size} bytes")
    else:
        print(f"  XCORE: NOT FOUND")
    
    if x86_img:
        print(f"  x86:   {x86_img.size[0]}x{x86_img.size[1]}, {x86_size} bytes")
    else:
        print(f"  x86:   NOT FOUND")
    
    # Compute metrics
    print("\n--- Computing Metrics (vs PIL Reference) ---")
    
    results = {"PIL Q50 (ref)": {"size": ref_size, "psnr": float('inf'), "ssim": 1.0, "mae": 0.0}}
    
    if xcore_img:
        xcore_arr = np.array(xcore_img)
        results["XCORE (VPU)"] = {
            "size": xcore_size,
            "psnr": compute_psnr(ref_arr, xcore_arr),
            "ssim": compute_ssim(ref_arr, xcore_arr),
            "mae": np.mean(np.abs(ref_arr.astype(float) - xcore_arr.astype(float)))
        }
    else:
        results["XCORE (VPU)"] = None
    
    if x86_img:
        x86_arr = np.array(x86_img)
        results["x86 (C ref)"] = {
            "size": x86_size,
            "psnr": compute_psnr(ref_arr, x86_arr),
            "ssim": compute_ssim(ref_arr, x86_arr),
            "mae": np.mean(np.abs(ref_arr.astype(float) - x86_arr.astype(float)))
        }
    else:
        results["x86 (C ref)"] = None
    
    # Print comparison table
    print_comparison_table(results)
    
    # Compare XCORE vs x86 directly
    if xcore_img and x86_img:
        print("\n--- XCORE vs x86 Direct Comparison ---")
        xcore_arr = np.array(xcore_img)
        x86_arr = np.array(x86_img)
        
        psnr_xc_x86 = compute_psnr(xcore_arr, x86_arr)
        ssim_xc_x86 = compute_ssim(xcore_arr, x86_arr)
        mae_xc_x86 = np.mean(np.abs(xcore_arr.astype(float) - x86_arr.astype(float)))
        
        print(f"  PSNR: {psnr_xc_x86:.2f} dB")
        print(f"  SSIM: {ssim_xc_x86:.4f}")
        print(f"  MAE:  {mae_xc_x86:.2f}")
    
    # Quality assessment
    print("\n--- Quality Assessment ---")
    all_good = True
    for name, data in results.items():
        if data is None:
            status = "? MISSING"
            all_good = False
        elif data['psnr'] >= 30 or data['psnr'] == float('inf'):
            status = "✓ GOOD (PSNR >= 30 dB)"
        elif data['psnr'] >= 20:
            status = "~ ACCEPTABLE (PSNR >= 20 dB)"
        else:
            status = "✗ POOR (PSNR < 20 dB)"
            all_good = False
        print(f"  {name}: {status}")
    
    if all_good:
        print("\n✓ All implementations produce acceptable quality!")
    
    # Display/save images
    save_path = cwd / "comparison.png" if args.save else None
    
    if args.show or args.save:
        display_images(
            input_path, ref_img, ref_size,
            xcore_img, results.get("XCORE (VPU)"),
            x86_img, results.get("x86 (C ref)"),
            save_path
        )
    
    return 0


if __name__ == "__main__":
    exit(main())
