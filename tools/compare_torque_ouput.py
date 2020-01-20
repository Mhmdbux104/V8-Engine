#!/usr/bin/env python
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""
Compare two folders and print any differences between files to both a
results file and stderr.

Specifically we use this to compare the output of Torque generator for
both x86 and x64 (-m32) toolchains.
"""

import difflib
import filecmp
import itertools
import os
import sys


def write(to_file, line):
  # Print line to both results file and stderr
  sys.stderr.write(line)
  to_file.write(line)


def check_side(dcmp, side, side_list, results_file):
  # Check that we do not have files only on one side of the comparison
  if side_list:
    with open(results_file, "w") as f:
      write(f, "Some files exist only in %s\n" % side)
      for fl in side_list:
        write(f, fl)
    sys.exit(1)


def check_deep(dcmp, results_file):
  # Check that we do not have content differences in the common files
  _, diffs, _ = filecmp.cmpfiles(
        dcmp.left, dcmp.right,
        dcmp.common_files, shallow=False)
  for name in diffs:
    with open(results_file, "w") as results:
      write(results, "File diff %s found in %s and %s" %
        (name, dcmp.left, dcmp.right))
      left_file = os.path.join(dcmp.left, name)
      right_file = os.path.join(dcmp.right, name)
      with open(left_file), open(right_file)  as f1, f2:
        diff = difflib.unified_diff(
            f1.readlines(), f2.readlines(),
            dcmp.left, dcmp.right)
        for l in itertools.islice(diff, 100):
          write(results, l)
      write(results, "\n\n")
  if diffs:
    sys.exit(1)


assert len(sys.argv) > 3

folder1 = sys.argv[1]
folder2 = sys.argv[2]
results_file = sys.argv[3]

dcmp = filecmp.dircmp(folder1, folder2)

check_side(dcmp, dcmp.left, dcmp.left_only, results_file)
check_side(dcmp, dcmp.right, dcmp.right_only, results_file)
check_deep(dcmp, results_file)
