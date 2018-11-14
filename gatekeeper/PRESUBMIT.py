# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os

def _CommonChecks(input_api, output_api):
  """Checks common to both upload and commit."""
  results = []
  affected_files = [
    os.path.join(input_api.PresubmitLocalPath(), 'builders.pyl'),
  ]
  base_path = input_api.PresubmitLocalPath()
  for file in os.listdir(base_path):
    try:
      with open(os.path.join(base_path, file)) as f:
        json.load(f)
    except Exception as e:
      results.extend(output_api.PresubmitError(e))
  return results


def CheckChangeOnUpload(input_api, output_api):
  results = []
  results.extend(_CommonChecks(input_api, output_api))
  return results


def CheckChangeOnCommit(input_api, output_api):
  results = []
  results.extend(_CommonChecks(input_api, output_api))
  return results
