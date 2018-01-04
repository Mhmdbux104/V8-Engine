# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import sys

from . import base


def print_failure_header(test):
  if test.output_proc.negative:
    negative_marker = '[negative] '
  else:
    negative_marker = ''
  print "=== %(label)s %(negative)s===" % {
    'label': test,
    'negative': negative_marker,
  }


class ResultsTracker(base.TestProcObserver):
  def __init__(self, count_subtests):
    super(ResultsTracker, self).__init__()
    self.failed = 0
    self.remaining = 0
    self.total = 0
    self.count_subtests = count_subtests

  def _next_test(self, test):
    self.total += 1
    self.remaining += 1
    # TODO(majeski): If count_subtests is set get number of subtests from the
    # next proc.

  def _result_for(self, test, result, is_last):
    if not is_last and not self.count_subtests:
      return

    self.remaining -= 1
    if result.has_unexpected_output:
      self.failed += 1


class SimpleProgressIndicator(base.TestProcObserver):
  def __init__(self):
    super(SimpleProgressIndicator, self).__init__()

    self._failed = []
    self._total = 0

  def _next_test(self, test):
    # TODO(majeski): Collect information about subtests, e.g. for each test
    # we create multiple variants.
    self._total += 1

  def _result_for(self, test, result, is_last):
    if result.has_unexpected_output:
      self._failed.append((test, result.output))

  def print_intro(self):
    print 'Running %i tests' % self._total

  def print_summary(self):
    crashed = 0
    print
    for test, output in self._failed:
      print_failure_header(test)
      if output.stderr:
        print "--- stderr ---"
        print output.stderr.strip()
      if output.stdout:
        print "--- stdout ---"
        print output.stdout.strip()
      print "Command: %s" % test.cmd.to_string()
      if output.HasCrashed():
        print "exit code: %d" % output.exit_code
        print "--- CRASHED ---"
        crashed += 1
      if output.HasTimedOut():
        print "--- TIMEOUT ---"
    if len(self._failed) == 0:
      print "==="
      print "=== All tests succeeded"
      print "==="
    else:
      print
      print "==="
      print "=== %i tests failed" % len(self._failed)
      if crashed > 0:
        print "=== %i tests CRASHED" % crashed
      print "==="


class VerboseProgressIndicator(SimpleProgressIndicator):
  def _result_for(self, test, result, is_last):
    super(VerboseProgressIndicator, self)._result_for(test, result, is_last)
    if result.has_unexpected_output:
      if result.output.HasCrashed():
        outcome = 'CRASH'
      else:
        outcome = 'FAIL'
    else:
      outcome = 'pass'
    print 'Done running %s: %s' % (test, outcome)
    sys.stdout.flush()
