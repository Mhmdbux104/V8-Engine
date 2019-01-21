# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from . import base


class Counter(object):
  def __init__(self):
    self.count = 0

  def increase(self):
    self.count += 1


class LoadFeedbackProc(base.TestProc):
  def __init__(self, counter):
    super(LoadFeedbackProc, self).__init__()
    self.counter = counter

  def next_test(self, test):
    self.counter.increase()
    self._send_test(test)

  def result_for(self, test, result):
    self._send_result(test, result)

class LoadProc(base.TestProc):
  """First processor in the chain that passes all tests to the next processor.
  """

  def __init__(self, tests, counter):
    super(LoadProc, self).__init__()

    self.tests = tests
    self.counter = counter

  def load_initial_tests(self, initial_batch_size):
    while self.counter.count < initial_batch_size:
      try:
        t = next(self.tests)
      except StopIteration:
        return

      self._send_test(t)

  def next_test(self, test):
    assert False, 'Nothing can be connected to the LoadProc'

  def result_for(self, test, result):
    try:
      self._send_test(next(self.tests))
    except StopIteration:
      # No more tests to load.
      pass
