# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from . import base


class LoadProc(base.TestProc):
  """First processor in the chain that passes all tests to the next processor.
  """

  def __init__(self, tests):
    super(LoadProc, self).__init__()
    self._tests = iter(tests)

  def load_tests(self, tests):
    loaded = set()
    for test in tests:
      if test.procid in loaded:
        print 'Warning: %s already obtained' % test.procid
        continue

      loaded.add(test.procid)
      self._send_test(test)

  def next_test(self, test):
    try:
      next_test = next(self._tests)
      self._send_test(next_test)
    except StopIteration:
      pass
    finally:
      self._send_test(test)

  def result_for(self, test, result):
    # Ignore all results.
    pass
