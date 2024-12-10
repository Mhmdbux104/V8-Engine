#!/usr/bin/env python3
# Copyright 2024 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

# FIXME: We need to copy this somehow into the out directory so that it works
# with the existing test drivers. We also need to get FileCheck as a new
# dependency... :)

import os
import sys
import subprocess

out_dir = os.path.dirname(sys.argv[0])
d8_cmd = [f"{out_dir}/d8", "--test"] + sys.argv[1:]
try:
  result = subprocess.Popen(d8_cmd, stdout=subprocess.PIPE)
  out = subprocess.check_output(["FileCheck-16", sys.argv[1]],
                                stdin=result.stdout)
  print(out)
  rc = result.wait()
  assert rc == 0, f"d8 returned non-zero return code: {rc}"
except:
  print(f"d8 command: {' '.join(d8_cmd)}")
  raise
