#!/usr/bin/env python
# Copyright 2014 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

outputs = [
  "./../out/gen/torque-generated/bit-fields-tq.h",
  "./../out/gen/torque-generated/builtin-definitions-tq.h",
  "./../out/gen/torque-generated/interface-descriptors-tq.inc",
  "./../out/gen/torque-generated/field-offsets-tq.h",
  "./../out/gen/torque-generated/class-verifiers-tq.cc",
  "./../out/gen/torque-generated/class-verifiers-tq.h",
  "./../out/gen/torque-generated/objects-printer-tq.cc",
  "./../out/gen/torque-generated/class-definitions-tq.cc",
  "./../out/gen/torque-generated/class-definitions-tq-inl.h",
  "./../out/gen/torque-generated/class-definitions-tq.h",
  "./../out/gen/torque-generated/class-debug-readers-tq.cc",
  "./../out/gen/torque-generated/class-debug-readers-tq.h",
  "./../out/gen/torque-generated/exported-macros-assembler-tq.cc",
  "./../out/gen/torque-generated/exported-macros-assembler-tq.h",
  "./../out/gen/torque-generated/csa-types-tq.h",
  "./../out/gen/torque-generated/instance-types-tq.h",
  "./../out/gen/torque-generated/internal-class-definitions-tq.h",
  "./../out/gen/torque-generated/internal-class-definitions-tq-inl.h",
]

for n in outputs:
  tor_file = []
  tor_x86_file = []
  with open(n) as f:
    tor_file = f.read().splitlines()
  with open(n.replace("torque-generated", 'torque-generated_x86')) as f:
    tor_x86_file = f.read().splitlines()
  for i in range(len(tor_file)):
    assert tor_file[i] == tor_x86_file[i]
