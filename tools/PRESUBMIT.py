# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.


TEST_DIRECTORIES = [
    'unittests',
    'builtins-pgo',
]


def CheckChangeOnCommit(input_api, output_api):
  tests = []
  for directory in TEST_DIRECTORIES:
    tests += input_api.canned_checks.GetUnitTestsInDirectory(
        input_api, output_api, directory, files_to_check=[r'.+_test\.py$'],
        run_on_python2=False)

  return input_api.RunTests(tests)
