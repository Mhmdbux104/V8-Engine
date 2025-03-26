#!/usr/bin/env python3

# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.

import subprocess
import argparse
import os
import filecmp
import tempfile
import shutil
import platform
import re
import sys
from pathlib import Path

# Parse args

parser = argparse.ArgumentParser(description='Generates builtins-effects.h.')
parser.add_argument(
    '--build-dir',
    default='out/x64.release',
    type=Path,
    help="""With which directory to build V8 and compute builtins-effects.h.""")

args = parser.parse_args()


# Some helpers
def run(cmd, **kwargs):
  print(f"# CMD: {cmd}")
  return subprocess.run(cmd, **kwargs, check=True)


V8_PATH = Path(__file__).parents[2]
GM = V8_PATH / 'tools' / 'dev' / 'gm.py'

target = V8_PATH / "src/builtins/builtins-effects.h"

# Build mksnapshot
run([f"{sys.executable}", f"{GM}", f"{args.build_dir}.mksnapshot"])

# Run mksnapshot
run([f"{args.build_dir / 'mksnapshot'}", "--builtins-effects-src", target])
