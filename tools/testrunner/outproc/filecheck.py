# Copyright 2025 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from . import base

import subprocess


class FileCheckOutProc(base.OutProc):
  """Processor for FileCheck-based expectations."""

  def __init__(self, expected_outcomes, js_file):
    super(FileCheckOutProc, self).__init__(expected_outcomes)
    self._js_file = js_file

  def _is_failure_output(self, output):
    res = subprocess.run(["vpython3", "-m", "filecheck", self._js_file],
                         input=output.stdout,
                         encoding="ascii",
                         capture_output=True)
    if res.returncode != 0 and "FileCheck failed" not in output.stderr:
      # FileCheck failed, add error to stderr (even though technically not
      # correct to report it back in the various UIs of testrunners.
      output.stderr += "\nFileCheck failed:\n" + res.stderr
    return res.returncode != 0
