#!/usr/bin/env python3
# Copyright 2023 the V8 project authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""
Ensures mksnapshot output is deterministic by comparing output from multiple
runs.
"""

import hashlib
import sys

from pathlib import Path

assert len(sys.argv) == 5
report = Path(sys.argv[1])
gendir = Path(sys.argv[2])
outdir = Path(sys.argv[3])
n_runs = int(sys.argv[4])


def md5(path):
  with open(path, 'rb') as f:
    return hashlib.md5(f.read()).digest()

def snapshot_file(i):
  return outdir / f'snapshot_blob_run_{i}.bin'

def builtins_file(i):
  return gendir / f'embedded_run_{i}.S'

def check(file_fun, type):
  different_hashes = set(md5(file_fun(i)) for i in range(n_runs))
  assert len(different_hashes) == 1, f'Non-deterministic {type}'

check(snapshot_file, 'shapshot')
check(builtins_file, 'embedded builtins')

with open(report, 'w') as f:
  f.write('Deterministic mksnapshot.')
