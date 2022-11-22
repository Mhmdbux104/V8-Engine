# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""Stack parsing module."""


class CrashInfo:
  """Parsed crash information."""

  def __init__(self):
    self.crash_stacktrace = ''
    self.crash_type = 'Dummy Type'
    self.crash_state = 'Dummy State'


class StackParser:
  """Stack parser."""

  def parse(self, stacktrace: str) -> CrashInfo:
    """Parse a stacktrace."""
    state = CrashInfo()
    state.crash_stacktrace = stacktrace

    return state
