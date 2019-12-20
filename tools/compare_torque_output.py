#!/usr/bin/env python
# Copyright 2014 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import sys
import platform

outputs = []

for filename in sys.argv[1:]:
  tor_file = []
  tor_x86_file = []
  with open(filename) as f:
    tor_file = f.read().splitlines()
  with open(filename.replace("torque-generated", 'torque-generated_x86')) as f:
    tor_x86_file = f.read().splitlines()
  for i in range(len(tor_file)):
    assert tor_file[i] == tor_x86_file[i]
