# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""Calculate arguments for the gcmole plugin based on flags passed to the
compiler for a typical target in V8.
"""

from pathlib import Path

import os
import re
import sys

DEFINES_RE = re.compile(r'^defines = (.*)$', re.M)
INCLUDES_RE = re.compile(r'^include_dirs = (.*)$', re.M)

print(Path(__file__))
BASE_DIR = Path(os.path.normpath(Path(__file__) / '..' / '..' / '..'))
print(BASE_DIR)

# This script is always called relative to the build directory root
# by ninja.
BUILD_DIR_ABS = Path(os.getcwd())
BUILD_DIR_REL = BUILD_DIR_ABS.relative_to(BASE_DIR)

assert BUILD_DIR_ABS.exists()

ninja_file = BUILD_DIR_ABS / 'obj' / 'v8_base_without_compiler.ninja'
assert ninja_file.exists()

with open(ninja_file) as f:
  ninja_config = f.read()

defines_match = DEFINES_RE.search(ninja_config)
assert defines_match
defines = defines_match.group(1)
assert defines

includes_match = INCLUDES_RE.search(ninja_config)
assert includes_match
includes = includes_match.group(1)
assert includes

# Include flags are relative to the build root. Make them relative to the
# base directory for gcmole.
# E.g. BUILD_DIR_REL = out/build and -I../../include gives -Iinclude.
include_flags = []
for flag in includes.strip().split():
  prefix, suffix = flag[:2], flag[2:]
  assert prefix == '-I'
  include_flags.append(prefix + os.path.normpath(BUILD_DIR_REL / suffix))

with open('v8_gcmole.args', 'w') as f:
  f.write(' '.join([defines] + include_flags))
