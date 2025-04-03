#!/usr/bin/env python3
# Copyright 2024 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import platform
import sys
import subprocess

d8_cmd = sys.argv[1:]
assert "d8" in d8_cmd[0], f"command = {' '.join(d8_cmd)}"
try:
  result = subprocess.Popen(d8_cmd, stdout=subprocess.PIPE)
  out = subprocess.check_output(["vpython3", "-m", "filecheck", sys.argv[2]],
                                stdin=result.stdout,
                                shell=platform.system() == 'Windows')
  print(out)
  rc = result.wait()
  assert rc == 0, f"d8 returned non-zero return code: {rc}"
except:
  print(f"d8 command: {' '.join(d8_cmd)}")
  raise
