#!/usr/bin/env python
# Copyright 2014 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import sys
import platform

print(platform.platform())
print(platform.system())
print(platform.release())
print(platform.version())

outputs = []
target_gen_dir = sys.argv[1]

for filename in sys.argv[2:]:
  outputs.append(filename)

for n in outputs:
  tor_file = []
  tor_x86_file = []
  with open(n) as f:
    tor_file = f.read().splitlines()
  with open(n.replace("torque-generated", 'torque-generated_x86')) as f:
    tor_x86_file = f.read().splitlines()
  for i in range(len(tor_file)):
    assert tor_file[i] == tor_x86_file[i]
