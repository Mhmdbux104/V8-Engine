#!/usr/bin/env python
# Copyright 2019 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os
import sys
import tempfile
import unittest

# Needed because the test runner contains relative imports.
TOOLS_PATH = os.path.dirname(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))))
sys.path.append(TOOLS_PATH)

from testrunner.testproc import base
from testrunner.testproc.variant import VariantProc


class FakeFilter(base.TestProcFilter):
  def __init__(self, filter_predicate):
    super(FakeFilter, self).__init__()

    self._filter_predicate = filter_predicate

    self.loaded = set()

  def next_test(self, test):
    should_filter = self._filter_predicate(test)

    if should_filter:
      return False

    self.loaded.add(test)
    return True

class FakeSuite(object):
  def __init__(self, name):
    self.name = name

class FakeTest(object):
  def __init__(self, procid):
    self.suite = FakeSuite("fake_suite")
    self.procid = procid

  def create_subtest(self, proc, subtest_id, **kwargs):
    return kwargs['variant']

class FakeVariantGen(object):
  def __init__(self, variants):
    self._variants = variants

  def gen(self, test):
    for variant in self._variants:
      flags, suffix = [], "fake_suffix"

      yield variant, flags, suffix

class TestVariantProcLoading(unittest.TestCase):
  def test_variant_processor_handles_failures(self):
    test = FakeTest("test")
    var_to_filter = FakeTest("var_to_filter")
    var_to_load = FakeTest("var_to_load")

    variants = {test: [var_to_filter, var_to_load]}
    variant_proc = VariantProc(variants=["to_filter", "to_load"])
    variant_proc._variant_gens = {
      "fake_suite": FakeVariantGen(variants[test])}
    fake_filter = FakeFilter(filter_predicate=(lambda t: t == var_to_filter))
    variant_proc._next_proc = fake_filter
    fake_filter._prev_proc = variant_proc
    is_loaded = variant_proc.next_test(test)
    self.assertTrue(is_loaded)
    self.assertIn(var_to_load, fake_filter.loaded)
    self.assertNotIn(var_to_filter, fake_filter.loaded)

if __name__ == '__main__':
  unittest.main()
