#!/usr/bin/env python3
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
from multiprocessing import Pool, cpu_count
import os
import subprocess
import sys

PROCESSES = 16 or cpu_count()
BASE_PATH = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TEST_CASES = os.path.join(BASE_PATH, 'workdir', 'output')
FUZZ_ONE = os.path.join(BASE_PATH, 'tools', 'fuzz_one.py')
RUN_ONE = os.path.join(BASE_PATH, 'tools', 'run_one.py')

os.chdir(BASE_PATH)

if os.path.exists(TEST_CASES):
  if not os.path.isdir(TEST_CASES) or os.listdir(TEST_CASES):
    sys.exit("'output' must be an empty directory")
else:
  os.mkdir(TEST_CASES)

# Use ~40000 for 24 hours of fuzzing on a modern work station.
RUNS = 8
if len(sys.argv) > 1:
  RUNS = int(sys.argv[1])

def run(n):
  """Multiprocessed function that executes a single fuzz session and
  afterwards executes all fuzz tests and collects the statistics.

  Args:
    n: Subdirectory index of this run.
  """
  subprocess.check_call([sys.executable, FUZZ_ONE, str(n)])
  subprocess.check_call([sys.executable, RUN_ONE, str(n)])
  test_dir = os.path.join(TEST_CASES, 'dir-%d' % n)
  with open(os.path.join(test_dir, 'stats.json')) as f:
    stats = json.load(f)
  with open(os.path.join(test_dir, 'failures.json')) as f:
    failures = json.load(f)
  return (stats, failures)


class Stats(object):
  def __init__(self):
    self.total = 0
    self.crash = 0
    self.timeout = 0
    self.slow = 0
    self.very_slow = 0
    self.failure = 0
    self.dupe = 0
    self.failures = []
    self.known_states = {}

  def add(self, stats, failures):
    # Aggregate common stats.
    self.total += stats['total']
    self.crash += stats['crash']
    self.timeout += stats['timeout']
    self.slow += stats['slow']
    self.very_slow += stats['very_slow']

    # Dedupe failures.
    for failure in failures:
      if failure['state'] in self.known_states:
        self.known_states[failure['state']] += 1
        self.dupe += 1
        continue

      self.known_states[failure['state']] = 1
      self.failure += 1
      self.failures.append(failure)

  @property
  def stats(self):
    return {
      'total': self.total,
      'crash': self.crash,
      'failure': self.failure,
      'dupe': self.dupe,
      'timeout': self.timeout,
      'slow': self.slow,
      'very_slow': self.very_slow,
    }

all_stats = Stats()
count = 0
pool = Pool(processes=PROCESSES)

# Iterate over all runs multiprocessed and merge the statistics and
# failure data of the single runs.
for stats, failures in pool.imap_unordered(run, range(RUNS)):
  all_stats.add(stats, failures)
  count += 1
  if count % max(1, int(RUNS / 20)) == 0:
    print('Progress: %d runs (%d%%)' % (count, count * 100 / RUNS))

  # Update overall stats.
  with open(os.path.join(TEST_CASES, 'stats.json'), 'w') as f:
    json.dump(all_stats.stats, f)
  with open(os.path.join(TEST_CASES, 'failures.json'), 'w') as f:
    json.dump(all_stats.failures, f)

print('Ran %(total)d test cases (%(timeout)d timeouts, '
      '(%(very_slow)d very slow, (%(slow)d slow, '
      '%(crash)d crashes, %(failure)d failures, %(dupe)d dupes)'
      % all_stats.stats)


failure_map = {}
for failure in all_stats.failures:
  failure_map[failure['state']] = failure


def limit_output(output):
  lines = list(output.splitlines())
  cut_lines = lines[-20:]
  if len(lines) != len(cut_lines):
    cut_lines = ['[...]'] + cut_lines
  return '\n'.join(cut_lines)


sorted_states = sorted(all_stats.known_states.items(), key=(lambda x: x[1]), reverse=True)

print('')
print('**************************************************************************************')
print('Overview:')
print('')
print('State, Count')

for state, count in sorted_states:
  print(f'{state}, {count}')

print('')
print('**************************************************************************************')
print('Details:')
print('')

for state, count in sorted_states:
  failure = failure_map[state]
  print('**************************************************************************************')
  print(f'State: {state}, Count: {count}')
  print(f'Source: {failure["input"]}')
  print(f'Original source: {failure["source"] or "n/a"}')
  print('Output:')
  print(limit_output(failure['output']))
  print('')
