# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import json


def _CheckTrialsConfig(input_api, output_api):
  config_file_path = "tools/clusterfuzz/clusterfuzz_trials_config.json"
  with open(config_file_path) as json_file:
    data = json.load(json_file)
    print(data)
  results = []
  return [output_api.PresubmitError(r) for r in results]

def _CommonChecks(input_api, output_api):
  """Checks common to both upload and commit."""
  checks = [
    _CheckTrialsConfig,
  ]

  return sum([check(input_api, output_api) for check in checks], [])

def CheckChangeOnCommit(input_api, output_api):
  results = []
  results.extend(_CommonChecks(input_api, output_api))
  results.extend(input_api.RunTests(input_api.canned_checks.GetUnitTestsInDirectory(
      input_api, output_api, '.', files_to_check=['v8_foozzie_test.py$'])))
  return results
