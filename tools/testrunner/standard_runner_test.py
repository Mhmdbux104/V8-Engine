#!/usr/bin/env python
# Copyright 2019 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os
import sys
import unittest

class TestSuiteTest(unittest.TestCase):
  def test_loader(self):
    suite = LoadTestSuite(config)

    slow_cases, fast_cases = suite.ReadTestCases()


    for suite in suites:
      slow_tests.chain(slow_cases)
      fast_tests.chain(fast_cases)

    return itertools.chain(slow_tests, fast_tests)
