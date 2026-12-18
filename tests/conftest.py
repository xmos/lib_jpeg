# Copyright 2025-2026 XMOS LIMITED.
# This Software is subject to the terms of the XMOS Public Licence: Version 1.
import shutil
from pathlib import Path

import pytest

ENCODE_OUTPUT_DIR = Path(__file__).parent / "integration" / "encode" / "output"

# Test outputs are not tests: don't scan them while collecting
collect_ignore_glob = ["integration/*/output"]


@pytest.hookimpl(tryfirst=True)
def pytest_sessionstart(session):
    """Fresh encode output folder, once per run in the main process (not in each xdist worker)."""
    if not hasattr(session.config, "workerinput"):
        shutil.rmtree(ENCODE_OUTPUT_DIR, ignore_errors=True)


@pytest.fixture
def level(request):
    return request.config.getoption("--level")

def pytest_addoption(parser):

    parser.addoption(
        "--level",
        action="store",
        default="smoke",
        choices=["smoke", "default", "extended"],
        help="Test coverage level",
    )

    parser.addoption(
        "--native",
        action="store_true",
        default=False,
        help="Run native (host, Linux) binaries instead of xsim",
    )


def pytest_terminal_summary(terminalreporter):
    """Print average PSNR/SSIM recorded by the encode tests (runs in the main process, works with xdist)."""
    reports = terminalreporter.stats.get("passed", []) + terminalreporter.stats.get("failed", [])
    props = [dict(r.user_properties) for r in reports if r.when == "call"]
    props = [p for p in props if "psnr_db" in p]
    if not props:
        return
    avg_psnr = sum(p["psnr_db"] for p in props) / len(props)
    avg_ssim = sum(p["ssim"] for p in props) / len(props)
    terminalreporter.write_sep("-", "encode quality")
    terminalreporter.write_line(f"images: {len(props)}  avg PSNR: {avg_psnr:.2f} dB  avg SSIM: {avg_ssim:.4f}")
