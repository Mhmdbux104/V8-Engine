# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from contextlib import contextmanager
from threading import Timer

LOGGING_INTERVAL_SEC = 0.2


class ProcessStats:
  def __init__(self, rss_max=0, vms_max=0):
    self.rss_max = rss_max
    self.vms_max = vms_max

  @property
  def available(self):
    return False

  def updated(self, memory_info):
    return AvailableProcessStats(
        max(self.rss_max, memory_info.rss),
        max(self.vms_max, memory_info.vms),
    )


class AvailableProcessStats(ProcessStats):
  @property
  def available(self):
    return True


# There are various ways where we don't produce any stats, represented
# by this null object, which can be used for direct comparisons - e.g.
# when psutil is not available or when not opting in via flags.
NO_STATS = ProcessStats()


class RepeatTimer(Timer):
  """Timer that repeats its target function."""
  def run(self):
    result = self.function(*self.args, **self.kwargs)
    while not result and not self.finished.wait(self.interval):
      result = self.function(*self.args, **self.kwargs)


class EmptyProcessLogger:
  @contextmanager
  def log_stats(self, process):
    yield NO_STATS


class PSUtilProcessLogger(EmptyProcessLogger):
  @contextmanager
  def log_stats(self, process):
    stats = [NO_STATS]
    try:
      process_handle = psutil.Process(process.pid)
    except psutil.NoSuchProcess:
      # Fetching process stats has an expected race condition with the
      # running process, which might just have ended already.
      yield stats[0]
      return

    def log_once():
      try:
        stats[0] = stats[0].updated(process_handle.memory_info())
        return False
      except psutil.NoSuchProcess:
        return True

    timer = RepeatTimer(LOGGING_INTERVAL_SEC, log_once)
    timer.start()
    try:
      yield stats[0]
    finally:
      timer.cancel()

    # Until we have joined the timer thread, we can't access the stats
    # without a race condition.
    timer.join()

try:
  # Process utils are only supported when we use vpython or when psutil is
  # installed.
  import psutil
  PROCESS_LOGGER = PSUtilProcessLogger()
except:
  PROCESS_LOGGER = EmptyProcessLogger()