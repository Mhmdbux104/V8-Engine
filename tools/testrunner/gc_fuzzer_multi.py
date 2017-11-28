#!/usr/bin/env python
#
# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.


from os.path import join
import multiprocessing
import os
import random
import shlex
import sys

# Adds testrunner to the path hence it has to be imported at the beggining.
import base_runner

from testrunner.local import commands
from testrunner.local import execution
from testrunner.local import progress
from testrunner.local import statusfile
from testrunner.local import testsuite
from testrunner.local import utils
from testrunner.local import verbose
from testrunner.local.pool import Pool
from testrunner.objects import context


DEFAULT_TESTS = ["mjsunit", "webkit"]
TIMEOUT_DEFAULT = 60

# Double the timeout for these:
SLOW_ARCHS = ["arm",
              "mipsel"]


class Job(object):
  def __init__(self, job_id, tests):
    self.id = job_id
    self.tests = tests
    self.test = self.tests[0]

  def Run(self, process_context):
    context = process_context.context
    try:
      for t in self.tests:
        t.SetSuiteObject(process_context.suites)

      d8testflag = []
      shell = self.test.suite.GetShellForTestCase(self.test)
      if shell == "d8":
        d8testflag = ["--test", "--quiet-load"]
      if utils.IsWindows():
        shell += ".exe"
      if context.random_seed:
        d8testflag += ["--random-seed=%s" % context.random_seed]
      files, flags, env = self.test.suite.GetParametersForTestCase(
        self.test, context)
      # Skip first test.
      files = files[:-1]
      files += map(lambda t: os.path.join('test', t.suite.name, t.path + ".js"),
                   self.tests)
      cmd = (
          context.command_prefix +
          [os.path.abspath(os.path.join(context.shell_dir, shell))] +
          d8testflag +
          context.extra_flags +
          flags +
          ["tools/testrunner/trycatch_loader.js", "--"] +
          files
      )
      timeout = 1000
    except Exception:
      return (self.id, output.Output(1, False, "", "", None), cmd)

    output = commands.Execute(cmd, context.verbose, timeout, env)
    return (self.id, output, ' '.join(cmd))


class GCFuzzerMulti(base_runner.BaseTestRunner):
  def _add_parser_options(self, parser):
    parser.add_option("--command-prefix",
                      help="Prepended to each shell command used to run a test",
                      default="")
    parser.add_option("--coverage", help=("Exponential test coverage "
                      "(range 0.0, 1.0) - 0.0: one test, 1.0 all tests (slow)"),
                      default=0.4, type="float")
    parser.add_option("--coverage-lift", help=("Lifts test coverage for tests "
                      "with a low memory size reached (range 0, inf)"),
                      default=20, type="int")
    parser.add_option("--dump-results-file", help="Dump maximum limit reached")
    parser.add_option("--extra-flags",
                      help="Additional flags to pass to each test command",
                      default="")
    parser.add_option("--isolates", help="Whether to test isolates",
                      default=False, action="store_true")
    parser.add_option("-j", help="The number of parallel tasks to run",
                      default=0, type="int")
    parser.add_option("-p", "--progress",
                      help=("The style of progress indicator"
                            " (verbose, dots, color, mono)"),
                      choices=progress.PROGRESS_INDICATORS.keys(),
                      default="mono")
    parser.add_option("--shard-count",
                      help="Split testsuites into this number of shards",
                      default=1, type="int")
    parser.add_option("--shard-run",
                      help="Run this shard from the split up tests.",
                      default=1, type="int")
    parser.add_option("-t", "--timeout", help="Timeout in seconds",
                      default= -1, type="int")
    parser.add_option("--random-seed", default=0,
                      help="Default seed for initializing random generator")
    parser.add_option("--fuzzer-random-seed", default=0,
                      help="Default seed for initializing fuzzer random "
                      "generator")
    parser.add_option("--stress-compaction", default=False, action="store_true",
                      help="Enable stress_compaction_random flag")

    parser.add_option("--test-group-size", default=100, type="int",
                      help="Amount of tests to combine into one")
    parser.add_option("--num-tests", default=100, type="int",
                      help="Amount of tests to be generated")
    parser.add_option("--allow-duplicates", default=False, action="store_true",
                       help="Enable multiple instances of the same test in the "
                       "group");

    parser.add_option("--distribution-factor1", help="DEPRECATED")
    parser.add_option("--distribution-factor2", help="DEPRECATED")
    parser.add_option("--distribution-mode", help="DEPRECATED")
    parser.add_option("--seed", help="DEPRECATED")
    return parser


  def _process_options(self, options):
    # Special processing of other options, sorted alphabetically.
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
    self.fuzzer_rng = random.Random(options.fuzzer_random_seed)
    return True

  def _do_execute(self, options, args):
    suite_paths = utils.GetSuitePaths(join(base_runner.BASE_DIR, "test"))

    if len(args) == 0:
      suite_paths = [ s for s in suite_paths if s in DEFAULT_TESTS ]
    else:
      args_suites = set()
      for arg in args:
        suite = arg.split(os.path.sep)[0]
        if not suite in args_suites:
          args_suites.add(suite)
      suite_paths = [ s for s in suite_paths if s in args_suites ]

    suites = []
    for root in suite_paths:
      suite = testsuite.TestSuite.LoadTestSuite(
          os.path.join(base_runner.BASE_DIR, "test", root))
      if suite:
        suites.append(suite)

    try:
      return self._execute(args, options, suites)
    except KeyboardInterrupt:
      return 2


  def _execute(self, args, options, suites):
    print(">>> Running tests for %s.%s" % (self.build_config.arch,
                                           self.mode_name))

    # Populate context object.
    timeout = options.timeout
    if timeout == -1:
      # Simulators are slow, therefore allow a longer default timeout.
      if self.build_config.arch in SLOW_ARCHS:
        timeout = 2 * TIMEOUT_DEFAULT;
      else:
        timeout = TIMEOUT_DEFAULT;

    timeout *= self.mode_options.timeout_scalefactor
    ctx = context.Context(self.build_config.arch,
                          self.mode_options.execution_mode,
                          self.outdir,
                          self.mode_options.flags, options.verbose,
                          timeout, options.isolates,
                          options.command_prefix,
                          options.extra_flags,
                          False,  # Keep i18n on by default.
                          options.random_seed,
                          True,  # No sorting of test cases.
                          0,  # Don't rerun failing tests.
                          0,  # No use of a rerun-failing-tests maximum.
                          False,  # No predictable mode.
                          False,  # No no_harness mode.
                          False,  # Don't use perf data.
                          False)  # Coverage not supported.

    num_tests = self._load_tests(args, options, suites, ctx)
    if num_tests == 0:
      print "No tests to run."
      return 0

    test_groups = self._group_tests(suites, ctx)
    if not options.allow_duplicates:
      test_groups = self._filter_groups(test_groups, options.test_group_size)
      if not test_groups:
        print 'Groups not big enough'
        return 0

    self.total = options.num_tests
    self.failed = []
    self.crashed = 0
    self.succeeded = 0
    self.remaining = options.num_tests

    self.indicator = progress.PROGRESS_INDICATORS[options.progress]()
    self.indicator.SetRunner(self)
    self.indicator.Starting()
    self._run(test_groups, ctx, options)
    self.indicator.Done()
    if self.failed:
      return 1
    if self.remaining:
      return 2
    return 0

  def _load_tests(self, args, options, suites, ctx):
    # Find available test suites and read test cases from them.
    variables = {
      "arch": self.build_config.arch,
      "asan": self.build_config.asan,
      "byteorder": sys.byteorder,
      "dcheck_always_on": self.build_config.dcheck_always_on,
      "deopt_fuzzer": False,
      "gc_fuzzer": True,
      "gc_stress": False,
      "gcov_coverage": self.build_config.gcov_coverage,
      "isolates": options.isolates,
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

    num_tests = 0
    test_id = 0
    for s in suites:
      s.ReadStatusFile(variables)
      s.ReadTestCases(ctx)
      if len(args) > 0:
        s.FilterTestCasesByArgs(args)
      s.FilterTestCasesByStatus(False)
      for t in s.tests:
        t.flags += s.GetStatusfileFlags(t)

      num_tests += len(s.tests)

    return num_tests

  def _group_tests(self, suites, ctx):
    groups = dict()
    for s in suites:
      for t in s.tests:
        _, flags, _ = t.suite.GetParametersForTestCase(t, ctx)
        key = '%s:%s' % (s, ''.join(sorted(flags)))
        if key not in groups:
          groups[key] = []
        groups[key].append(t)

    return groups.values()

  def _filter_groups(self, groups, size):
    return filter(lambda g: len(g) >= size, groups)

  def _run(self, groups, ctx, options):
    pool = Pool(options.j)

    group_map = dict()

    try:
      suite_names = set(map(lambda g: g[0].suite.name, groups))
      it = pool.imap_unordered(
        fn=self._run_test,
        gen=self._gen_tests(groups,
                            group_map,
                            options.num_tests,
                            options.test_group_size,
                            options.allow_duplicates,
                            options.stress_compaction),
        process_context_fn=execution.MakeProcessContext,
        process_context_args=[ctx, suite_names]
      )
      for result in it:
        if result.heartbeat:
          self.indicator.Heartbeat()
          continue
        group_id, output, cmd = result.value
        test_group = group_map[group_id]
        del group_map[group_id]
        self.remaining -= 1

        # Pretend that the result is for one test case.
        test = test_group[0]
        test.output = output
        is_err = test.suite.GetOutcome(test) != statusfile.PASS
        if is_err:
          self.failed.append(test)
        else:
          self.succeeded += 1
        self.indicator.HasRun(test, is_err, cmd)
    finally:
      pool.terminate()

  def _gen_tests(self, groups, group_map, count, size, duplicates=False,
                 stress_compaction=False):
    for i in xrange(0, count):
      group = self.fuzzer_rng.choice(groups)
      if not duplicates:
        sample = self.fuzzer_rng.sample(group, size)
      else:
        sample = [self.fuzzer_rng.choice(group) for _ in xrange(0, size)]
      sample = [t.CopyAddingFlags(t.variant, []) for t in sample]

      fuzzer_seed = self._next_fuzzer_seed()
      sample[0].flags += ['--fuzzer_random_seed', str(fuzzer_seed),
                          '--stress_marking', '100']
      if stress_compaction:
        sample[0].flags.append('--stress_compaction_random')

      group_map[i] = sample
      yield [Job(i, sample)]
    return

  def _next_fuzzer_seed(self):
    fuzzer_seed = None
    while not fuzzer_seed:
      fuzzer_seed = self.fuzzer_rng.randint(-2147483648, 2147483647)
    return fuzzer_seed

  def _run_test(self, job, process_context):
    return job.Run(process_context)


if __name__ == '__main__':
  sys.exit(GCFuzzerMulti().execute())
