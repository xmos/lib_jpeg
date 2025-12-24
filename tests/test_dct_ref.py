# Copyright 2025 XMOS LIMITED.
# This Software is subject to the terms of the XMOS Public Licence: Version 1.

"""
Unit tests for lib_jpeg DCT and RGB2YCbCr reference implementations.

Uses Unity framework (throw the switch) running on xsim.
"""

import pytest
import subprocess
import os
from pathlib import Path


def test_dct_ref(level, capfd):
    """Run lib_jpeg unit tests on xsim."""

    binary = Path(__file__).parent / "test_dct_ref" / "bin" / "test_dct_ref.xe"
    
    if not binary.exists():
        pytest.skip(f"Binary not found: {binary}")
    
    # On Windows, need to source XMOS environment
    xmos_env = os.environ.get("XMOS_TOOL_PATH")
    if xmos_env:
        xsim_path = Path(xmos_env) / "bin" / "xsim.exe"
    else:
        # Try default install location
        xsim_path = Path(r"C:\Program Files\XMOS\XTC\15.3.1\bin\xsim.exe")
    
    if not xsim_path.exists():
        pytest.skip(f"xsim not found at {xsim_path}")
    
    # Run on simulator
    result = subprocess.run(
        [str(xsim_path), str(binary)],
        capture_output=True,
        text=True,
        timeout=60
    )
    
    # Print output for debugging
    print(result.stdout)
    if result.stderr:
        print("STDERR:", result.stderr)
    
    # Check for Unity OK result (0 Failures)
    assert "0 Failures" in result.stdout, f"Tests failed:\n{result.stdout}"
