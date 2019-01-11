#!/usr/bin/env python
# Copyright 2019 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import sys

from testrunner.local import testsuite, statusfile


class FakeTestCase(testsuite.TestCase):
  pass

class TestSuite(testsuite.TestSuite):
  def _test_class(self):
    return FakeTestCase

  def ListTests(self):
    fast, slow = map(self._create_test, (case for case in ["fast", "slow"]))
    slow._statusfile_outcomes.append(statusfile.SLOW)

    return [fast, slow]

def GetSuite(*args, **kwargs):
  return TestSuite(*args, **kwargs)
