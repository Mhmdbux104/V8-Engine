#!/usr/bin/env python
#
# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.


import multiprocessing
import os
import random
import shlex
import sys

# Adds testrunner to the path hence it has to be imported at the beggining.
import base_runner

from testrunner.local import testsuite
from testrunner.local import utils
from testrunner.local import verbose
from testrunner.objects import context
from testrunner.objects import testcase
from testrunner.outproc import base as outproc
from testrunner.testproc import progress
from testrunner.testproc.base import TestProcProducer
from testrunner.testproc.execution import ExecutionProc
from testrunner.testproc.loader import LoadProc
from testrunner.testproc.progress import ResultsTracker


TIMEOUT_DEFAULT = 60

# Double the timeout for these:
SLOW_ARCHS = ["arm",
              "mipsel"]


class GCFuzzerMulti(base_runner.BaseTestRunner):
  def __init__(self, *args, **kwargs):
    super(GCFuzzerMulti, self).__init__(*args, **kwargs)

    self.fuzzer_rng = None

  def _add_parser_options(self, parser):
    parser.add_option("--command-prefix",
                      help="Prepended to each shell command used to run a test",
                      default="")
    parser.add_option("--extra-flags",
                      help="Additional flags to pass to each test command",
                      default="")
    parser.add_option("-j", help="The number of parallel tasks to run",
                      default=0, type="int")
    parser.add_option("-p", "--progress",
                      help="The style of progress indicator (verbose, mono)",
                      choices=['verbose', 'mono'],
                      default="mono")
    parser.add_option("-t", "--timeout", help="Timeout in seconds",
                      default= -1, type="int")
    parser.add_option("--random-seed", default=0,
                      help="Default seed for initializing random generator")
    parser.add_option("--fuzzer-random-seed", default=0,
                      help="Default seed for initializing fuzzer random "
                      "generator")

    parser.add_option("--max-group-size", default=100, type="int")
    parser.add_option("--min-group-size", default=2, type="int")
    parser.add_option("--base-tests-count", default=100, type="int",
                      dest="tests_count",
                      help="Number of base tests to generate before adding"
                           "flags and stressing seed")
    parser.add_option("--allow-duplicates", action="store_true")

    # Append the flag to each test
    parser.add_option("--stress-marking", action="store_true")
    parser.add_option("--stress-scavenge", action="store_true")
    parser.add_option("--stress-compaction", action="store_true")
    parser.add_option("--stress-gc-interval", default=0, type="int")

    # For each test create two subtests, one with the flag, one without
    parser.add_option("--optional-stress-marking", action="store_true")
    parser.add_option("--optional-stress-scavenge", action="store_true")
    parser.add_option("--optional-stress-compaction", action="store_true")
    parser.add_option("--optional-stress-gc-interval", default=0, type="int")

    parser.add_option("--stress-fuzzer-seed", default=1, type="int")

    return parser


  def _process_options(self, options):
    options.command_prefix = shlex.split(options.command_prefix)
    options.extra_flags = shlex.split(options.extra_flags)
    if options.j == 0:
      options.j = multiprocessing.cpu_count()
    while options.random_seed == 0:
      options.random_seed = random.SystemRandom().randint(-2147483648,
                                                          2147483647)
    while options.fuzzer_random_seed == 0:
      options.fuzzer_random_seed = random.SystemRandom().randint(-2147483648,
                                                                 2147483647)

    if options.min_group_size > options.max_group_size:
      print ('min_group_size (%d) cannot be larger than max_group_size (%d)' %
             options.min_group_size, options.max_group_size)

      raise base_runner.TestRunnerError()

    return True

  def _do_execute(self, options, args):
    suite = testsuite.TestSuite.LoadTestSuite(
        os.path.join(self.basedir, 'test', 'mjsunit'))
    ctx = self._create_context(options)
    self._load_tests(args, suite, ctx)

    loader = MjsunitMultiLoader(options.min_group_size,
                                options.max_group_size,
                                options.allow_duplicates,
                                options.j,
                                options.tests_count,
                                random.Random(options.fuzzer_random_seed))

    tests_count = [options.tests_count]

    flag_appenders = []
    def add_flag(flag, is_optional=False):
      flag_appenders.append(FlagAppenderProc(flag, is_optional=is_optional))
      if is_optional:
        tests_count[0] *= 2
    if options.stress_marking or options.optional_stress_marking:
      add_flag('--stress-marking=100', options.optional_stress_marking)
    if options.stress_scavenge or options.optional_stress_scavenge:
      add_flag('--stress-scavenge=100', options.optional_stress_scavenge)
    if options.stress_compaction or options.optional_stress_compaction:
      add_flag('--stress-compaction-random', options.optional_stress_compaction)
    if options.stress_gc_interval or options.optional_stress_gc_interval:
      val = options.stress_gc_interval or options.optional_stress_gc_interval
      add_flag('--random-gc-interval=%d' % val,
               options.optional_stress_gc_interval)
    if flag_appenders:
      flag_appenders.append(SeedAppenderProc(
          '--fuzzer-random-seed',
          random.Random(options.fuzzer_random_seed),
          count=options.stress_fuzzer_seed))
      tests_count[0] *= options.stress_fuzzer_seed

    indicator = INDICATORS[options.progress](tests_count[0])
    results = ResultsTracker(count_subtests=False)
    execution = ExecutionProc(options.j, ctx)

    procs = [
      loader,
    ] + flag_appenders + [
      results,
      indicator,
      execution,
    ]

    for i in xrange(0, len(procs) - 1):
      procs[i].connect_to(procs[i + 1])

    loader.load_tests(suite.tests)
    indicator.starting()
    execution.start()
    indicator.finished()

    if results.failed:
      return 1
    if results.remaining:
      return 2
    return 0

  def _create_context(self, options):
    timeout = options.timeout
    if timeout == -1:
      # Simulators are slow, therefore allow a longer default timeout.
      if self.build_config.arch in SLOW_ARCHS:
        timeout = 2 * TIMEOUT_DEFAULT;
      else:
        timeout = TIMEOUT_DEFAULT;

    timeout *= self.mode_options.timeout_scalefactor
    return context.Context(self.build_config.arch,
                           self.mode_options.execution_mode,
                           self.outdir,
                           self.mode_options.flags, options.verbose,
                           timeout,
                           False,  # isolates
                           options.command_prefix,
                           options.extra_flags,
                           False,  # Keep i18n on by default.
                           options.random_seed,
                           True,  # No sorting of test cases.
                           0,  # Don't rerun failing tests.
                           0,  # No use of a rerun-failing-tests maximum.
                           False,  # No no_harness mode.
                           False,  # Don't use perf data.
                           False)  # Coverage not supported.

  def _load_tests(self, args, suite, ctx):
    variables = {
      "arch": self.build_config.arch,
      "asan": self.build_config.asan,
      "byteorder": sys.byteorder,
      "dcheck_always_on": self.build_config.dcheck_always_on,
      "deopt_fuzzer": False,
      "gc_fuzzer": True,
      "gc_stress": False,
      "gcov_coverage": self.build_config.gcov_coverage,
      "isolates": False,
      "mode": self.mode_options.status_mode,
      "msan": self.build_config.msan,
      "no_harness": False,
      "no_i18n": self.build_config.no_i18n,
      "no_snap": self.build_config.no_snap,
      "novfp3": False,
      "predictable": self.build_config.predictable,
      "simulator": utils.UseSimulator(self.build_config.arch),
      "simulator_run": False,
      "system": utils.GuessOS(),
      "tsan": self.build_config.tsan,
      "ubsan_vptr": self.build_config.ubsan_vptr,
    }

    suite.ReadStatusFile(variables)
    suite.ReadTestCases(ctx)
    if len(args) > 0:
      suite.FilterTestCasesByArgs(args)
    suite.FilterTestCasesByStatus(False)


class MultiLoader(LoadProc):
  def __init__(self, min_group_size, max_group_size, allow_duplicates,
               parallel_jobs, count, rng):
    super(MultiLoader, self).__init__()

    self._min_group_size = min_group_size
    self._max_group_size = max_group_size
    self._allow_duplicates = allow_duplicates
    self._parallel_jobs = min(parallel_jobs, count)
    self._count = count
    self._loaded = 0
    self._rng = rng
    self._groups = []

  def load_tests(self, tests):
    groups = {}
    for t in tests:
      key = self._test_group(t)
      if key is None:
        # skip
        continue
      if key not in groups:
        groups[key] = []
      groups[key].append(t)
    if self._allow_duplicates:
      groups = groups.values()
    else:
      groups = [g for g in groups.values()
                if len(g) >= self._min_group_size]
    if not groups:
      print 'No tests to run'
      return

    for g in groups:
      self._groups += [g] * len(g)

    for _ in xrange(0, self._parallel_jobs):
      self._send_next_test()

  def _test_group(self, test):
    raise NotImplementedError()

  def result_for(self, test, result, is_last):
    if is_last:
      self._send_next_test()

  def _send_next_test(self):
    if self._loaded == self._count:
      return
    self._loaded += 1

    group = self._rng.choice(self._groups)
    if self._allow_duplicates:
      size = self._rng.randint(self._min_group_size, self._max_group_size)
    else:
      size = self._rng.randint(self._min_group_size, min(self._max_group_size,
                                                         len(group)))
    tests = []
    while len(tests) < size:
      tests += self._rng.sample(group, min(size - len(tests), len(group)))

    name = '#%d[%d]' % (self._loaded, size)
    grouped_test = self._create_test(name, tests)
    self._send_test(grouped_test)

  def _create_test(self, name, tests):
    return self._grouped_test_class()(name, tests)

  def _grouped_test_class(self):
    raise NotImplementedError()


class MjsunitMultiLoader(MultiLoader):
  def _test_group(self, test):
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

  def _grouped_test_class(self):
    return MjsunitGroupedTest


class MjsunitGroupedTest(testcase.TestCase):
  def __init__(self, name, tests):
    super(MjsunitGroupedTest, self).__init__(tests[0].suite, '', name)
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
      super(MjsunitGroupedTest, self)._get_cmd_params(ctx) +
      self._tests[0]._mjsunit_files +
      ['tools/testrunner/trycatch_loader.js', '--'] +
      [t._files_suffix[0] for t in self._tests]
    )

  def _get_source_flags(self):
    return self._tests[0]._get_source_flags()

  def _get_statusfile_flags(self):
    return self._tests[0]._get_statusfile_flags()


class MonoProgressIndicator(progress.MonochromeProgressIndicator):
  def __init__(self, tests_count):
    super(MonoProgressIndicator, self).__init__()
    self._total = tests_count

  def _on_next_test(self, test):
    pass


class VerboseProgressIndicator(progress.VerboseProgressIndicator):
  def __init__(self, tests_count):
    super(VerboseProgressIndicator, self).__init__()
    self._total = tests_count

  def _on_next_test(self, test):
    pass


INDICATORS = {
  'mono': MonoProgressIndicator,
  'verbose': VerboseProgressIndicator,
}


class FlagAppenderProc(TestProcProducer):
  def __init__(self, flag, is_optional):
    super(FlagAppenderProc, self).__init__('FlagAppender[%s]' % flag)
    self._flag = flag
    self._is_optional = is_optional
    self._test_gens = {}

  def _next_test(self, test):
    self._test_gens[test.procid] = iter(self._gen(test))
    self._send_next_test(test)

  def _result_for(self, test, subtest, result, is_last):
    if is_last and self._send_next_test(test):
      is_last = False
    self._send_result(subtest, result, is_last)

  def _gen(self, test):
    subtest = self._create_subtest(test, 1)
    subtest.variant_flags = subtest.variant_flags + [self._flag]
    yield subtest
    if self._is_optional:
      yield self._create_subtest(test, 2)

  def _send_next_test(self, test):
    try:
      self._send_test(next(self._test_gens[test.procid]))
      return True
    except StopIteration:
      return False


class SeedAppenderProc(FlagAppenderProc):
  def __init__(self, flag, rng, count=1):
    super(SeedAppenderProc, self).__init__(flag, is_optional=False)
    self._rng = rng
    self._count = count

  def _gen(self, test):
    for i in xrange(0, self._count):
      subtest = self._create_subtest(test, i)
      subtest.variant_flags = (
          subtest.variant_flags +
          ['%s=%d' % (self._flag, self._next_seed())]
      )
      yield subtest

  def _next_seed(self):
    seed = None
    while not seed:
      seed = self._rng.randint(-2147483648, 2147483647)
    return seed


if __name__ == '__main__':
  sys.exit(GCFuzzerMulti().execute())
