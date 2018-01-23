# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from collections import defaultdict
import time

from . import base
from ..objects import testcase
from ..outproc import base as outproc


class CombinerProc(base.TestProc):
  def __init__(self, rng, min_group_size, max_group_size, allow_duplicates,
               parallel_jobs, count, duration_sec=0):
    super(CombinerProc, self).__init__()

    self._rng = rng
    self._min_size = min_group_size
    self._max_size = max_group_size
    self._allow_duplicates = allow_duplicates
    self._parallel_jobs = parallel_jobs
    self._current_num = 0
    self._count = count
    self._duration_sec = duration_sec

    if allow_duplicates:
      min_group_size = None
    # {suite name: groups}
    self._groups = defaultdict(lambda: TestGroups(min_group_size))
    self._combiners = {}

    self._start_time = time.time()

  def setup(self, requirement=base.DROP_RESULT):
    # Combiner is not able to pass results (even as None) to the previous
    # processor.
    assert requirement == base.DROP_RESULT
    self._next_proc.setup(base.DROP_RESULT)

  def next_test(self, test):
    group_key = self._get_group_key(test)
    if not group_key:
      # Test not suitable for combining
      return

    self._groups[test.suite.name].add_test(group_key, test)
    if self._try_send_next_test():
      while self._parallel_jobs > 1:
        self._try_send_next_test()
        self._parallel_jobs -= 1

  def result_for(self, test, result):
    self._try_send_next_test()

  def _get_group_key(self, test):
    combiner =  self._get_combiner(test.suite.name)
    if not combiner:
      print ('>>> Warning: There is no combiner for %s testsuite' %
             test.suite.name)
      return None
    return combiner.get_group_key(test)

  def _try_send_next_test(self):
    if self._duration_sec:
      if time.time() - self._start_time > self._duration_sec:
        return False
    elif self._current_num >= self._count:
      return False

    combined_test = self._create_new_test()
    if not combined_test:
      # Not enough tests
      return False

    self._send_test(combined_test)
    return True

  def _create_new_test(self):
    suite = self._select_suite()
    groups = self._groups[suite]
    combiner = self._get_combiner(suite)

    max_size = self._rng.randint(self._min_size, self._max_size)
    sample = groups.sample(self._rng, max_size, self._allow_duplicates)
    if not sample:
      return None

    self._current_num += 1
    return combiner.combine('%s-%d' % (suite, self._current_num), sample)

  # TODO(majeski): more suites?
  def _select_suite(self):
    return 'mjsunit'

  def _get_combiner(self, suitename):
    if suitename != 'mjsunit':
      return None

    combiner = self._combiners.get(suitename)
    if not combiner:
      combiner = MjsunitCombiner()
      self._combiners[suitename] = combiner
    return combiner


class TestGroups(object):
  def __init__(self, min_group_size=None):
    self._min_group_size = min_group_size
    self._growing_groups = defaultdict(list)
    self._groups = defaultdict(list)
    self._keys = []

  def add_test(self, key, test):
    if key in self._groups or not self._min_group_size:
      self._groups[key].append(test)
      self._keys.append(key)
      return

    self._growing_groups[key].append(test)

    # This group is now eligible to be selected
    if len(self._growing_groups[key]) >= self._min_group_size:
      self._groups[key] = self._growing_groups[key]
      self._keys += [key] * len(self._groups[key])
      del self._growing_groups[key]

  def sample(self, rng, max_size, allow_duplicates):
    assert allow_duplicates or max_size >= self._min_group_size

    # Not enough tests in the groups
    if not self._groups:
      return None

    group_key = rng.choice(self._keys)
    tests = self._groups[group_key]
    if not allow_duplicates:
      return rng.sample(tests, min(len(tests), max_size))
    return [rng.choice(tests) for _ in xrange(0, max_size)]


class Combiner(object):
  def get_group_key(self, test):
    raise NotImplementedError()

  def combine(self, name, tests):
    return self._combined_test_class()(name, tests)

  def _combined_test_class(self):
    raise NotImplementedError()


class MjsunitCombiner(Combiner):
  def get_group_key(self, test):
    if (len(test._files_suffix) > 1 or
        test._env or
        not test._mjsunit_files or
        test._source_files):
      return None

    source_flags = test._get_source_flags()
    if ('--expose-trigger-failure' in source_flags or
        '--throws' in source_flags):
      return None

    source_code = test.get_source()
    # Maybe we could just update the tests to await all async functions they
    # call?
    if 'async' in source_code:
      return None

    return str(sorted(list(set(source_flags + test._get_statusfile_flags()))))

  def _combined_test_class(self):
    return MjsunitCombinedTest


class MjsunitCombinedTest(testcase.TestCase):
  def __init__(self, name, tests):
    super(MjsunitCombinedTest, self).__init__(tests[0].suite, '', name)
    self._tests = tests

  def _prepare_outcomes(self, force_update=True):
    self._statusfile_outcomes = outproc.OUTCOMES_PASS
    self.expected_outcomes = outproc.OUTCOMES_PASS

  def _get_shell_with_flags(self, ctx):
    shell = 'd8'
    shell_flags = ['--test', '--disable-abortjs', '--quiet-load']
    if ctx.random_seed:
      shell_flags.append('--random-seed=%s' % ctx.random_seed)
    return shell, shell_flags

  def _get_cmd_params(self, ctx):
    return (
      super(MjsunitCombinedTest, self)._get_cmd_params(ctx) +
      self._tests[0]._mjsunit_files +
      ['tools/testrunner/trycatch_loader.js', '--'] +
      [t._files_suffix[0] for t in self._tests]
    )

  def _get_source_flags(self):
    return self._tests[0]._get_source_flags()

  def _get_statusfile_flags(self):
    return self._tests[0]._get_statusfile_flags()
