#!/usr/bin/env python
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""
Compare two folders and print any differences between files to both a
results file and stderr

Specifically we use this to compare the output of Torque generator for
both x86 and x64 (-m32) toolchains
"""

import difflib
import filecmp
import sys


def print_diff_files(dcmp, results):
  # Recusively find and print differences in current folder and all subfolders
  for name in dcmp.diff_files:
    write(results, "diff_file %s found in %s and %s" % (name, dcmp.left, dcmp.right))
    with open(dcmp.left + '/' + name) as f1:
      with open(dcmp.right + '/' + name) as f2:
        diff = difflib.unified_diff(f1.readlines(), f2.readlines(), dcmp.left, dcmp.right)
        for l in [next(diff) for _ in xrange(100)]:
          write(results, l)
    write(results, "\n\n")
    for sub_dcmp in dcmp.subdirs.values():
      print_diff_files(sub_dcmp, results)


def write(to_file, line):
  # Print line to both results file and stderr
  sys.stderr.write(line)
  to_file.write(line)


assert len(sys.argv) > 3

folder1 = sys.argv[1]
folder2 = sys.argv[2]
results_file = sys.argv[3]

dcmp = filecmp.dircmp(folder1, folder2)
if dcmp.diff_files:
  with open(results_file, "w") as f:
    print_diff_files(dcmp, f)
  sys.exit(1)
