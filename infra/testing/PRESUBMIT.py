# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os

THIS_DIR = os.path.dirname(os.path.abspath(__file__))

def _CheckForErrors(file_path, raw_pyl):
  try:
    # Eval python literal file.
    full_test_spec = ast.literal_eval(raw_pyl)
  except SyntaxError as e:
    return ['Pyl parsing failed for %s. Error:\n%s' % (file_path, e)]


def CheckChangeOnCommit(input_api, output_api):
  results = []
  for file_path in os.listdir(THIS_DIR):
    if not file_path.endswith('.pyl'):
      continue
    with open(file_path) as f:
      results += _CheckForErrors(file_path, f.read())
  return [output_api.PresubmitError(r) for r in results]