# Copyright 2018 the V8 project authors. All rights reserved.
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
                         input=output.stdout.encode("utf-8"))
    return res.returncode != 0
