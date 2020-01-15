#!/usr/bin/env python
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import re
import subprocess
import sys

assert len(sys.argv) > 3

def process_output(pargs):
  return subprocess.Popen(pargs,
    stdout=subprocess.PIPE,
    stderr=subprocess.PIPE).communicate()[0]

folder_diffs = process_output(['diff', '-q', '-r', sys.argv[1], sys.argv[2]])
if folder_diffs:
  with open(sys.argv[3], "w") as results_file:
    results_file.write(folder_diffs + '\n')
    file_differences = [line for line in folder_diffs.split('\n') if line]
    for diff_line in file_differences:
      pattern = r'Files (.*) and (.*) differ'
      diff_command = re.sub(pattern, r'diff \1 \2', diff_line)
      results_file.write('\n\n%s\n' % diff_command)
      results_file.write(process_output(diff_command.split()))

if folder_diffs:
  print(folder_diffs)
  sys.exit(1)
