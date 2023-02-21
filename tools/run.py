#!/usr/bin/env python3
# Copyright 2014 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""This program wraps an arbitrary command since gn currently can only execute
scripts."""

import subprocess
import sys

result = subprocess.run(sys.argv[1:], capture_output=True)
rc = result.returncode
if rc != 0:
  # Windows error codes such as 0xC0000005 and 0xC0000409 are much easier
  # to recognize and differentiate in hex.
  if rc < -100:
    # Print negative hex numbers as positive by adding 2^32.
    print('Return code is %08X' % (rc + 2**32))
  else:
    print('Return code is %d' % rc)
  print('=== stdout ===')
  print(result.stdout)
  print('=== stderr ===')
  print(result.stderr)
sys.exit(rc)
