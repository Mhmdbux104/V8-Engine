#!/usr/bin/env python
# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os
import sys

from testrunner.local import command


def has_different_allocations(output1, output2):
  def allocation_str(stdout):
    for line in reversed((stdout or '').splitlines()):
      if line.startswith('### Allocations = '):
        self.printed_allocations = True
        return line
    return ""
  return (allocation_str(output1) != allocation_str(output2))


def main(args):
  cmd = command.Command(args[0], args[1:])

  previous = None

  for run in range(1, 4):
    output = cmd.execute()
    if run == 1 and output.HasTimedOut():
      # If we get a timeout in the first run, we are already in an
      # unpredictable state. Just report it as a failure and don't rerun.
      # TODO(machenbach): Print stdout and stderr?
      print 'Test timed out'
      return 1
    if run > 1 and has_different_allocations(previous, output.stdout):
      # From the second run on, check for different allocations. If a
      # difference is found, call the indicator twice to report both tests.
      # All runs of each test are counted as one for the statistic.
      
      print 'Test timed out'
      return 1
    elif test.run >= 3:
      # No difference on the third run -> report a success.
      self.remaining -= 1
      self.succeeded += 1
      test.output = result[1]
      self.indicator.HasRun(test, False)
    else:
      # No difference yet and less than three runs -> add another run and
      # remember the output for comparison.
      test.run += 1
      test.output = result[1]
      pool.add([TestJob(test.id, test.cmd, test.run)])
    previous = output.stdout


if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))