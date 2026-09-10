# Copyright 2026 XMOS LIMITED.
# This Software is subject to the terms of the XMOS Public Licence: Version 1.
# This file builds all examples in the examples folder within a single script.

import subprocess
from string import Template
from pathlib import Path

generator = "Ninja"
make = "ninja"

cwd = Path(__file__).parent.absolute()
cmake_template = Template(f'cmake -G {generator} -S $src_dir -B $src_dir/build --fresh')
xmake_template = Template(f'{make} -C $src_dir/build')

# List of folders
examples = [
    "app_xs3_encode_ddr",
    "app_encode_sram",
    "app_xs3_decode_file",
]

# Run each command
for example in examples:
    src_dir = cwd / example
    # cmake
    cmake_cmd = cmake_template.substitute(src_dir=src_dir)
    cmake_result = subprocess.run(cmake_cmd, shell=True, check=True)
    # build
    xmake_cmd = xmake_template.substitute(src_dir=src_dir)
    xmake_result = subprocess.run(xmake_cmd, shell=True, check=True)

print("\n>> build OK")
