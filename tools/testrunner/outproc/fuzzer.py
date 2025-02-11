# Copyright 2025 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from . import base


class OutProc(base.OutProc):
  """
  Fuzzers are allowed to return -1 or 0 (see
  https://llvm.org/docs/LibFuzzer.html#rejecting-unwanted-inputs).
  """

  def _is_failure_output(self, output):
    # -1 gets converted to 255.
    return output.exit_code != 0 and output.exit_code != 255
