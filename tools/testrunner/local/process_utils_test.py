#!/usr/bin/env python3
# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import psutil
import threading
import unittest

from collections import namedtuple
from mock import patch

import process_utils


Process = namedtuple('Process', 'pid')
MemoryInfo = namedtuple('MemoryInfo', 'rss, vms')


class TestStats(unittest.TestCase):
  def test_update(self):
    stats = process_utils.ProcessStats()
    self.assertFalse(stats.available)

    stats.update(MemoryInfo(17, 42))
    self.assertTrue(stats.available)
    self.assertEqual(17, stats.max_rss)
    self.assertEqual(42, stats.max_vms)

    stats.update(MemoryInfo(23, 23))
    self.assertTrue(stats.available)
    self.assertEqual(23, stats.max_rss)
    self.assertEqual(42, stats.max_vms)

  def test_null(self):
    stats = process_utils.NullProcessStats()
    self.assertFalse(stats.available)
    stats.update(MemoryInfo(17, 42))
    self.assertFalse(stats.available)
    self.assertEqual(0, stats.max_rss)
    self.assertEqual(0, stats.max_vms)


class TestRepeatTimer(unittest.TestCase):
  """Test that timer bails out when target returns True."""
  def test_once(self):
    count = [0]

    def run():
      count[0] += 1
      return True

    timer = process_utils.RepeatTimer(0.01, run)
    timer.start()
    timer.join()
    self.assertEqual(1, count[0])

  def test_loop(self):
    """Test that timer is called at least a number of times before
    bailing out.
    """
    count = [0]

    def run():
      count[0] += 1
      if count[0] > 5:
        return True

    timer = process_utils.RepeatTimer(0.01, run)
    timer.start()
    timer.join()
    self.assertLess(5, count[0])

  def test_cancel(self):
    """Test that we get only the initial iteration on immediate cancel."""
    count = [0]

    def run():
      count[0] += 1

    timer = process_utils.RepeatTimer(60, run)
    timer.start()
    timer.cancel()
    timer.join()
    self.assertEqual(1, count[0])


class TestProcessLogger(unittest.TestCase):
  def test_null(self):
    with process_utils.EmptyProcessLogger().log_stats(None) as stats:
      pass
    self.assertEqual(process_utils.NO_STATS, stats)

  def test_basic(self):
    """Test three iterations of probing with mocked psutil."""
    done = threading.Event()
    results = [MemoryInfo(17, 101), MemoryInfo(2, 11), MemoryInfo(23, 42)]

    class FakeProcess:
      def __init__(self, process):
        self.iter = iter(results)

      def memory_info(self):
        try:
          return self.iter.__next__()
        except StopIteration:
          done.set()
          raise psutil.NoSuchProcess(123)

    logger = process_utils.PSUtilProcessLogger(0.01)
    with patch('psutil.Process', FakeProcess):
      with logger.log_stats(Process(123)) as stats:
        done.wait()

    self.assertTrue(stats.available)
    self.assertEqual(23, stats.max_rss)
    self.assertEqual(101, stats.max_vms)

  def test_fast_process(self):
    """Test a process that finished fast."""
    class FakeProcess:
      def __init__(self, process):
        raise psutil.NoSuchProcess(123)

    logger = process_utils.PSUtilProcessLogger(0.01)
    with patch('psutil.Process', FakeProcess):
      with logger.log_stats(Process(123)) as stats:
        pass

    self.assertEqual(process_utils.NO_STATS, stats)

if __name__ == '__main__':
  unittest.main()
