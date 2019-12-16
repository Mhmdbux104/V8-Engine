#!/usr/bin/env python
# Copyright 2014 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

tor_outputs = [
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/bit-fields-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/builtin-definitions-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/interface-descriptors-tq.inc",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/field-offsets-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/class-verifiers-tq.cc",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/class-verifiers-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/objects-printer-tq.cc",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/class-definitions-tq.cc",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/class-definitions-tq-inl.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/class-definitions-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/class-debug-readers-tq.cc",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/class-debug-readers-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/exported-macros-assembler-tq.cc",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/exported-macros-assembler-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/csa-types-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/instance-types-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/internal-class-definitions-tq.h",
  "/usr/local/google/home/almuthanna/fetched/v8/v8/out/gen/torque-generated/internal-class-definitions-tq-inl.h"
]

for n in tor_outputs:
  tor_file = []
  tor_x86_file = []
  with open(n) as f:
    tor_file = f.read().splitlines()
  with open(n.replace("torque-generated", 'torque-generated_x86')) as f:
    tor_x86_file = f.read().splitlines()
  for i in range(len(tor_file)):
    if not tor_file[i] == tor_x86_file[i]:
      print(n)
      print(tor_file[i])
      print(tor_x86_file[i])
