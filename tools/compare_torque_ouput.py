#!/usr/bin/env python
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import re
import subprocess
import sys


def process_output(pargs):
  return subprocess.Popen(pargs,
    stdout=subprocess.PIPE,
    stderr=subprocess.PIPE).communicate()[0]


assert len(sys.argv) > 3

folder1 = sys.argv[1]
folder2 = sys.argv[2]
results_file = sys.argv[3]

folder_diffs = process_output(['diff', '-q', '-r', folder1, folder2])
if folder_diffs:
  with open(results_file, "w") as f:
    f.write(folder_diffs + '\n')
    file_differences = [line for line in folder_diffs.split('\n') if line]
    for diff_line in file_differences:
      pattern = r'Files (.*) and (.*) differ'
      diff_command = re.sub(pattern, r'diff \1 \2', diff_line)
      f.write('\n\n%s\n' % diff_command)
      f.write(process_output(diff_command.split()))
  print(folder_diffs)
  sys.exit(1)
