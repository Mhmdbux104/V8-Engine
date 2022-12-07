#!/usr/bin/env python3
# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os
import sys
import json
import unittest

TOOLS_PATH = os.path.dirname(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.append(TOOLS_PATH)

TEST_DATA_ROOT = os.path.join(TOOLS_PATH, 'testrunner', 'testproc', 'testdata')

from testrunner.testproc.clusterfuzz_util import analyze_crash


class TestScript(unittest.TestCase):

  example_logs_path = os.path.join(TEST_DATA_ROOT, 'example_logs')
  expected_results_path = os.path.join(TEST_DATA_ROOT, 'expected_results')

  skipped_tests = [
      'type_assertion_1.txt',
      'data_race_clusterfuzz.txt',
      'thread_sanitizer.txt',
      'data_race.txt',
      'static_assertion_2.txt',
      'static_assertion_1.txt',
      'type_assertion_2.txt',
  ]

  def logs_test(self, test_file=None):
    for subdir, dirs, files in os.walk(self.example_logs_path):
      for file in files:
        if file in self.skipped_tests:
          continue
        if test_file and file != test_file:
          continue
        filepath = subdir + os.sep + file
        exp_filepath = self.expected_results_path + os.sep + file.replace(
            '.txt', '.json')
        with self.subTest(test_name=file[:-4]):
          with open(filepath) as f:
            lines = f.read()
            result = analyze_crash(lines)
            with open(exp_filepath, 'r') as exp_f:
              expectation = json.load(exp_f)
              self.assertDictEqual(result, expectation)

  def test_all(self):
    self.logs_test()


if __name__ == '__main__':
  unittest.main()
