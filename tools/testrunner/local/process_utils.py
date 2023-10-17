# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from contextlib import contextmanager
from threading import Timer

LOGGING_INTERVAL_SEC = 0.2

class ProcessStatsHandle:
  def __init__(self):
    self.stats = None

  def get_stats(self):
    return self.stats


NO_STATS = ProcessStatsHandle()


class RepeatTimer(Timer):
  """Timer that repeats its target function."""
  def run(self):
    self.function(*self.args, **self.kwargs)
    while not self.finished.wait(self.interval):
      self.function(*self.args, **self.kwargs)


class EmptyProcessLogger:
  @contextmanager
  def log_stats(self, process):
    yield NO_STATS


class PSUtilProcessLogger(EmptyProcessLogger):
  @contextmanager
  def log_stats(self, process):
    stats_handle = ProcessStatsHandle()
    process_handle = psutil.Process(process.pid)

    def log_once():
      try:
        stats_handle.stats = process_handle.memory_info()
      except psutil.NoSuchProcess:
        # Fetching process stats has an expected race condition with the
        # running process, which might just have ended already.
        pass

    timer = RepeatTimer(LOGGING_INTERVAL_SEC, log_once)
    timer.start()
    try:
      yield stats_handle
    finally:
      timer.cancel()

    # Until we have joined the timer thread, we can't access the stats_handle
    # without a race condition.
    timer.join()

try:
  # Process utils are only supported when we use vpython or when psutil is
  # installed.
  import psutil
  PROCESS_LOGGER = PSUtilProcessLogger()
except:
  PROCESS_LOGGER = EmptyProcessLogger()