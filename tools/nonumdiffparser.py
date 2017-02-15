#!/usr/bin/env python

# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import sys
from collections import deque

old_filename = sys.argv[1]
new_filename = sys.argv[2]
context_lines = int(sys.argv[3])

def gen_file_lines(filename):
  def generator():
    with open(filename) as f:
      desired_line_num = yield
      for line_num, line in enumerate(f, start=1):
        if line_num == desired_line_num:
          # Yield the line contents (skipping the new-line) and ready to get the
          # next one.
          desired_line_num = yield line[:-1]
        elif desired_line_num < line_num:
          raise Exception("Line %d already passed (now on %d)" %
                          (desired_line_num, line_num))

  ret = generator()
  # send None to the generator to initialise it.
  ret.send(None)
  return ret

old_file_line_gen = gen_file_lines(old_filename)
new_file_line_gen = gen_file_lines(new_filename)

is_new_block = True
# Counter for printing context lines after the change.
print_after = 0
# Circular buffer for saving context lines before a change.
pre_context_buf = deque(maxlen=context_lines)

def print_diff_line(file_line_gen, line_num, prefix, suffix='\033[m'):
  global is_new_block
  global print_after

  # Print a simple separator between blocks.
  # TODO(leszeks): Print line numbers here.
  if is_new_block:
    print '\033[1;36m@@ ------ @@\033[m'
    is_new_block = False

  # Dump out anything in the pre-context buffer.
  for context_line in pre_context_buf:
    print ' %s' % context_line
  pre_context_buf.clear()

  line = file_line_gen.send(line_num)
  print '%s%s%s' % (prefix, line, suffix)
  print_after = context_lines

for line in sys.stdin:
  try:
    if line[0] == ' ':
      context_line = old_file_line_gen.send(int(line[1:]))
      if print_after > 0:
        print_after -= 1
        print ' %s' % context_line
      else:
        # If our pre-context buffer is full before we append to it, then we must
        # have started a new diff block.
        if len(pre_context_buf) == context_lines:
          is_new_block = True
        pre_context_buf.append(context_line)

    elif line[0] == '-':
      print_diff_line(old_file_line_gen, int(line[1:]), '\033[1;31m-')
    elif line[0] == '+':
      print_diff_line(new_file_line_gen, int(line[1:]), '\033[1;32m+')
    else:
      raise Exception("Unexpected line prefix '%s'" % line[0])

  except Exception as e:
    print "Error for input line '%s'" % line
    raise e
