# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import subprocess
import pathlib

# This line is 'magic' in that git-cl looks for it to decide whether to
# use Python3 instead of Python2 when running the code in this file.
USE_PYTHON3 = True

def _CheckLint(input_api, output_api):
  root = pathlib.Path(input_api.PresubmitLocalPath())
  vpython_spec =  root / '.lint-vpython'
  workdir = root / 'data'
  lint_exe = workdir / 'tools' / 'lint' / 'lint.py'
  test_path = root / 'local-tests'/ 'test'
  command = [
    'vpython',
    '-vpython-spec',
    vpython_spec,lint_exe,
    '--exceptions',
    'lint.exceptions',
    test_path
  ]
  if not subprocess.call(command, cwd=workdir):
    return [output_api.PresubmitError("Test262 lint failed.")]
  return []

def _CommonChecks(input_api, output_api):
  checks = [
    _CheckLint,
  ]
  return sum([check(input_api, output_api) for check in checks], [])

def CheckChangeOnCommit(input_api, output_api):
  return _CommonChecks(input_api, output_api)

def CheckChangeOnUpload(input_api, output_api):
  return _CommonChecks(input_api, output_api)
