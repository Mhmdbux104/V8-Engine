#!/usr/bin/env python
# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""
Wrapper script for verify-predictable mode. D8 is expected to be compiled with
v8_enable_verify_predictable.

The actual test command is expected to be passed to this wraper as is. E.g.:
predictable_wrapper.py path/to/d8 --test --predictable --flag1 --flag2

The command is run up to three times and the printed allocation hash is
compared. Differences are reported as errors.
"""

import sys

from testrunner.local import command


def main(args):
  printed_allocations = [False]
  def has_different_allocations(output1, output2):
    def allocation_str(stdout):
      for line in reversed((stdout or '').splitlines()):
        if line.startswith('### Allocations = '):
          printed_allocations[0] = True
          return line
      return ""
    return (allocation_str(output1) != allocation_str(output2))

  cmd = command.Command(args[0], args[1:])

  previous = None
  for run in range(1, 4):
    print '### Predictable run #%d' % run
    output = cmd.execute()
    if output.stdout:
      print '### Stdout:'
      print output.stdout
    if output.stderr:
      print '### Stderr:'
      print output.stderr
    print '### Return code: %s' % output.exit_code
    if output.HasTimedOut():
      # If we get a timeout in any run, we are in an unpredictable state. Just
      # report it as a failure and don't rerun.
      # TODO(machenbach): Print stdout and stderr?
      print '### Test timed out'
      return 1
    if (previous is not None and
        has_different_allocations(previous, output.stdout)):
      # From the second run on, check for different allocations.
      print '### Different allocations'
      return 2
    elif run >= 3:
      # No difference on the third run.
      if printed_allocations[0]:
        # -> report a success.
        return 0
      else:
        print ('### Test had no allocation output. Ensure this is built '
               'with v8_enable_verify_predictable and that '
               '--verify-predictable is passed at the cmd line.')
        return 3
    else:
      # No difference yet and less than three runs -> continue and
      # remember the output for comparison.
      previous = output.stdout
  # Unreachable.
  assert False


if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))
