# Copyright 2021 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from collections import deque

from . import base


class SequenceProc(base.TestProc):
  def __init__(self, max_heavy):
    super(SequenceProc, self).__init__()
    self.max_heavy = max_heavy
    self.n_heavy = 0
    self.buffer = deque()

  def next_test(self, test):
    if test.is_heavy:
      if self.n_heavy < self.max_heavy:
        print("Sending " + test.procid)
        used = self._send_test(test)
        if used:
          self.n_heavy += 1
        return used
      else:
        self.buffer.append(test)
        return False
    else:
      return self._send_test(test)

  def result_for(self, test, result):
    if test.is_heavy:
      print("Received " + test.procid)
      self.n_heavy -= 1
      while self.buffer:
        next_test = self.buffer.popleft()
        print("Sending " + next_test.procid)
        if self._send_test(next_test):
          self.n_heavy += 1
          break

    self._send_result(test, result)
