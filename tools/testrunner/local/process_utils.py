# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from contextlib import contextmanager
from threading import Timer

LOGGING_INTERVAL_SEC = 0.2


class ProcessStats:
  """Storage class for process statistics indicating if data is available."""
  def __init__(self):
    self.max_rss = 0
    self.max_vms = 0
    self.available = False

  def update(self, memory_info):
    self.max_rss = max(self.max_rss, memory_info.rss)
    self.max_vms = max(self.max_vms, memory_info.vms)
    self.available = True


class NullProcessStats:
  @property
  def max_rss(self):
    return 0

  @property
  def max_vms(self):
    return 0

  @property
  def available(self):
    return False


# There are various ways where we don't produce any stats, e.g.
# when psutil is not available or when not opting in via flags.
# This null object is a placeholder representing the stats in this case.
NO_STATS = NullProcessStats()


class RepeatTimer(Timer):
  """Timer that repeats its target function. The timer also stops when the
  target returns True.
  """
  def run(self):
    result = self.function(*self.args, **self.kwargs)
    while not result and not self.finished.wait(self.interval):
      result = self.function(*self.args, **self.kwargs)


class EmptyProcessLogger:
  @contextmanager
  def log_stats(self, process):
    """When wrapped, logs memory statistics of the Popen process argument.

    This base-class version can be used as a null object to turn off the
    feature, yielding null-object stats.
    """
    yield NO_STATS


class PSUtilProcessLogger(EmptyProcessLogger):
  @contextmanager
  def log_stats(self, process):
    try:
      process_handle = psutil.Process(process.pid)
    except psutil.NoSuchProcess:
      # Fetching process stats has an expected race condition with the
      # running process, which might just have ended already.
      yield NO_STATS
      return

    stats = ProcessStats()
    def log_once():
      try:
        stats.update(process_handle.memory_info())
        return False
      except psutil.NoSuchProcess:
        # When the process has already ended, we also end the timer thread
        # early and don't start another iteration.
        return True

    timer = RepeatTimer(LOGGING_INTERVAL_SEC, log_once)
    timer.start()
    try:
      yield stats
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
