# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import json
import collections
def _CheckTrialsConfig(input_api, output_api):
  results = []

  with open("/usr/local/google/home/almuthanna/fetched/v8/v8/tools/clusterfuzz/clusterfuzz_trials_config.json") as json_file:
    trials = json.load(json_file)
    for trial in trials:
      if trial['app_name']:
        results.append(output_api.PresubmitError("C++ lint check failed"))
        # results.append(output_api.PresubmitError('Wrong app_name for %s trial' % trial['app_args']))
      # if(collections.Counter(trial.keys()) == collections.Counter([u'app_args', u'app_name', u'probability'])):
      #   results.append(output_api.PresubmitError('Wrong keys for trial %s' % 'aaa'))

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
