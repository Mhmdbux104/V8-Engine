#!/usr/bin/env python
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.


"""
Tool to execute multiprocessed fuzzing and testing sessions.

Expects a single parameter with the number of sessions.

Regularly updates a stats.json and failures.json during executions. E.g.
stay up-to-date with:
cat workdir/output/stats.json | python -m json.tool
"""

# TODO(machenbach): This is currently tailored for differential fuzzing
# with foozzie. It could be generalized, but that'd require duplicating
# clusterfuzz' stack analysis to some degree. E.g. understanding asan
# or DCHECK failures.

from __future__ import print_function

import json
import math
from multiprocessing import Pool, cpu_count
import os
import random
import subprocess
import sys

PROCESSES = cpu_count()
BASE_PATH = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEST_CASES = os.path.join(BASE_PATH, 'workdir', 'output')
RUN_ONE = os.path.join(BASE_PATH, 'tools', 'run_one.py')

BATCH_SIZE = 64

os.chdir(BASE_PATH)

assert os.path.exists(TEST_CASES)


def run(index):
  """

  Args:
    n: Subdirectory index of this run.
  """
  subprocess.check_call([sys.executable, RUN_ONE, str(index)])
  with open(os.path.join(TEST_CASES, 'stats-%d.json' % index)) as f:
    stats = json.load(f)
  with open(os.path.join(TEST_CASES, 'failures-%d.json' % index)) as f:
    failures = json.load(f)
  return (stats, failures)


class Stats(object):
  def __init__(self):
    self.total = 0
    self.crash = 0
    self.timeout = 0
    self.failure = 0
    self.failures = []
    self.known_states = set()

  def add(self, stats, failures):
    # Aggregate common stats.
    self.total += stats['total']
    self.crash += stats['crash']
    self.timeout += stats['timeout']

    for failure in failures:
      self.failure += 1
      self.failures.append(failure)

  @property
  def stats(self):
    return {
      'total': self.total,
      'crash': self.crash,
      'failure': self.failure,
      'timeout': self.timeout,
    }

all_stats = Stats()
count = 0
pool = Pool(processes=PROCESSES)

# Iterate over all runs multiprocessed and merge the statistics and
# failure data of the single runs.


def list_stuff():
  index = 1
  while True:
    f = 'fuzz-%d.js' % index
    fu = os.path.join(TEST_CASES, f)
    if not os.path.exists(fu):
      break
    yield index
    index += 64


for stats, failures in pool.imap_unordered(run, list_stuff()):
  all_stats.add(stats, failures)
  count += 1
  if count % 16 == 0:
    print('Progress: %d runs' % (count * 64))

  # Update overall stats.
  with open(os.path.join(TEST_CASES, 'stats.json'), 'w') as f:
    json.dump(all_stats.stats, f)
  with open(os.path.join(TEST_CASES, 'failures.json'), 'w') as f:
    json.dump(all_stats.failures, f)

print('Ran %(total)d test cases (%(timeout)d timeouts, '
      '%(crash)d crashes, %(failure)d failures'
      % all_stats.stats)

for failure in all_stats.failures:
  print(failure)
