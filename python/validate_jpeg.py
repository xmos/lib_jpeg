#!/usr/bin/env python3
# Copyright 2025-2026 XMOS LIMITED.
# This Software is subject to the terms of the XMOS Public Licence: Version 1.
"""
Validate JPEG output from lib_jpeg encoder.

Features:
  - Verify JPEG is valid and decodable
  - Calculate checksum (same method as C code)
  - Compare against reference image
  - Optionally display images side-by-side

Usage:
  python validate_jpeg.py                         # Default: app_xs3_encode_sram/test.jpg
  python validate_jpeg.py --target ddr            # Validate app_xs3_encode_ddr output
  python validate_jpeg.py --target x86            # Validate app_x86_encode output
  python validate_jpeg.py --file path/to/test.jpg # Custom file
  python validate_jpeg.py --show                  # Display comparison
"""

import argparse
from pathlib import Path
from PIL import Image
import hashlib


def validate_jpeg(jpeg_path, reference_path=None):
    """
    Validate a JPEG file and compute metrics.
    
    Returns:
        dict with validation results, or None on failure
    """
    if not jpeg_path.exists():
        print(f"ERROR: {jpeg_path} not found")
        return None
    
    result = {
        'path': jpeg_path,
        'valid': False,
        'size': 0,
        'checksum': 0,
        'width': 0,
        'height': 0,
        'mode': '',
    }
    
    # File size
    result['size'] = jpeg_path.stat().st_size
    
    # Calculate checksum (sum of all bytes, same as C code)
    data = jpeg_path.read_bytes()
    result['checksum'] = sum(data) & 0xFFFFFFFF
    
    # Try to decode with PIL
    try:
        img = Image.open(jpeg_path)
        result['width'], result['height'] = img.size
        result['mode'] = img.mode
        result['valid'] = True
        
        # Verify dimensions match reference if provided
        if reference_path and reference_path.exists():
            ref_img = Image.open(reference_path)
            if ref_img.size == img.size:
                result['dimensions_match'] = True
            else:
                result['dimensions_match'] = False
                result['ref_size'] = ref_img.size
                
    except Exception as e:
        result['error'] = str(e)
    
    return result


def display_comparison(jpeg_path, reference_path):
    """Display JPEG alongside reference using matplotlib."""
    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("Install matplotlib for display: pip install matplotlib")
        return
    
    fig, axes = plt.subplots(1, 2, figsize=(10, 5))
    
    if reference_path and reference_path.exists():
        ref_img = Image.open(reference_path)
        axes[0].imshow(ref_img)
        axes[0].set_title(f"Reference\n{reference_path.name}")
    else:
        axes[0].text(0.5, 0.5, "No reference", ha='center', va='center')
        axes[0].set_title("Reference")
    axes[0].axis('off')
    
    if jpeg_path.exists():
        test_img = Image.open(jpeg_path)
        axes[1].imshow(test_img)
        size = jpeg_path.stat().st_size
        axes[1].set_title(f"Encoded\n{jpeg_path.name} ({size} bytes)")
    else:
        axes[1].text(0.5, 0.5, "Not found", ha='center', va='center')
        axes[1].set_title("Encoded")
    axes[1].axis('off')
    
    plt.tight_layout()
    plt.show()


def main():
    parser = argparse.ArgumentParser(
        description="Validate JPEG output from lib_jpeg encoder",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=__doc__
    )
    parser.add_argument("--target", choices=["ddr", "sram", "x86"], default="sram",
                        help="Target example to validate (default: sram)")
    parser.add_argument("--file", type=str, default=None,
                        help="Custom JPEG file path to validate")
    parser.add_argument("--reference", type=str, default=None,
                        help="Reference image path for comparison")
    parser.add_argument("--show", action="store_true",
                        help="Display images side-by-side")
    
    args = parser.parse_args()
    
    # Determine paths based on target
    cwd = Path(__file__).parent.resolve()
    lib_jpeg = cwd.parent
    
    if args.file:
        jpeg_path = Path(args.file)
        reference_path = Path(args.reference) if args.reference else None
    else:
        if args.target == "ddr":
            example_folder = lib_jpeg / "examples" / "app_xs3_encode_ddr"
        elif args.target == "x86":
            example_folder = lib_jpeg / "examples" / "app_x86_encode"
            jpeg_path = example_folder / "test_x86.jpg"
        else:  # sram
            example_folder = lib_jpeg / "examples" / "app_xs3_encode_sram"
        
        if args.target != "x86":
            jpeg_path = example_folder / "test.jpg"
        reference_path = example_folder / "imgs" / "output.jpg"
    
    print("=" * 60)
    print("lib_jpeg Output Validation")
    print("=" * 60)
    print(f"Target: {args.target}")
    print(f"File:   {jpeg_path}")
    
    # Validate
    result = validate_jpeg(jpeg_path, reference_path)
    
    if result is None:
        print("\nFAIL: File not found")
        return 1
    
    print("\n--- Validation Results ---")
    
    if result['valid']:
        print(f"Status:     VALID")
        print(f"Dimensions: {result['width']}x{result['height']}")
        print(f"Mode:       {result['mode']}")
        print(f"Filesize:   {result['size']} bytes")
        print(f"Checksum:   0x{result['checksum']:08X}")
        
        if 'dimensions_match' in result:
            if result['dimensions_match']:
                print(f"Reference:  Dimensions match ✓")
            else:
                print(f"Reference:  WARNING - Size mismatch!")
                print(f"            Output: {result['width']}x{result['height']}")
                print(f"            Reference: {result.get('ref_size', 'unknown')}")
        
        print("\nPASS: JPEG is valid")
        
        if args.show:
            display_comparison(jpeg_path, reference_path)
        
        return 0
    else:
        print(f"Status: INVALID")
        print(f"Error:  {result.get('error', 'Unknown error')}")
        print("\nFAIL: JPEG validation failed")
        return 1


if __name__ == "__main__":
    exit(main())
