#!/usr/bin/env python3
# Copyright 2024 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os
import sys
from types import SimpleNamespace
import unittest

# Needed because the test runner contains relative imports.
TOOLS_PATH = os.path.dirname(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.append(TOOLS_PATH)

from testrunner.testproc import filter


def test_mock(suite, name):
  suite = SimpleNamespace(name=suite)
  return SimpleNamespace(suite=suite, name=name)


def context_mock(device_type):
  driver = SimpleNamespace(device_type=device_type)
  command = SimpleNamespace(driver=driver)
  return SimpleNamespace(command=command)


class TestAndroidDeviceFilterProc(unittest.TestCase):

  def test_android_nexus_bullhead(self):
    ctx = context_mock('bullhead')
    sandbox_test = test_mock('unittests', 'sandbox/wasm-table-import')
    mjsunit_test = test_mock('mjsunit', 'regress/wasm/regress-ubsan')

    proc = filter.AndroidDeviceTypeFilterProc('android', ctx)
    self.assertTrue(proc._filter(sandbox_test))
    self.assertFalse(proc._filter(mjsunit_test))

  def test_android_pixel_panther(self):
    ctx = context_mock('panther')
    test = test_mock('unittests', 'sandbox/wasm-table-import')

    proc = filter.AndroidDeviceTypeFilterProc('android', ctx)
    self.assertFalse(proc._filter(test))

  def test_no_android(self):
    test = test_mock('unittests', 'sandbox/wasm-table-import')

    proc = filter.AndroidDeviceTypeFilterProc('linux', None)
    self.assertFalse(proc._filter(test))


if __name__ == '__main__':
  unittest.main()
