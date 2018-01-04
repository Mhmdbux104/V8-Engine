# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from . import base


class LoadProc(base.TestProc):
  def load_tests(self, tests):
    for test in tests:
      self._send_test(test)

  def result_for(self, test, result, is_last):
    pass
