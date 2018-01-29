# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import time
import signal

from . import base


class TimeoutProc(base.TestProcObserver):
  def __init__(self, duration_sec):
    super(TimeoutProc, self).__init__()
    self._duration_sec = duration_sec
    self._start = time.time()
    self._ctrlc = False

    signal.signal(signal.SIGINT, self._on_ctrlc)

  def _on_next_test(self, test):
    self._on_event()

  def _on_result_for(self, test, result):
    self._on_event()

  def _on_ctrlc(self, _1, _2):
    print 'ctrl-c!'
    self._ctrlc = True

  def _on_event(self):
    if not self.is_stopped:
      if self._ctrlc or time.time() - self._start > self._duration_sec:
        self.stop()
