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

assert len(sys.argv) > 2

build_dir = Path(sys.argv[1])
assert build_dir.exists()

ninja_file = build_dir / 'obj' / 'v8_base_without_compiler.ninja'
assert ninja_file.exists()


def as_json(kv):
  assert '=' in kv
  k, v = kv.split('=', 1)
  return k, json.loads(v)


with open(ninja_file) as f:
  ninja_config = f.read()

defines_match = DEFINES_RE.search(ninja_config)
assert defines_match

defines = defines_match.group(1)
assert defines

with open(sys.argv[2], 'w') as f:
  f.write(defines)
