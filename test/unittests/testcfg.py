# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os

from testrunner.local import command
from testrunner.local import utils
from testrunner.local.testsuite import TestSuite, StandardVariantGenerator
from testrunner.objects.testcase import TestCase


class GoogleTestSuite(TestSuite):
  def ListTests(self, context):
    shell = os.path.abspath(os.path.join(context.shell_dir, self.name))
    if utils.IsWindows():
      shell += ".exe"

    output = None
    for i in xrange(3): # Try 3 times in case of errors.
      cmd = command.Command(
        cmd_prefix=context.command_prefix,
        shell=shell,
        args=['--gtest_list_tests'] + context.extra_flags)
      output = cmd.execute()
      if output.exit_code == 0:
        break
      print "Test executable failed to list the tests (try %d).\n\nCmd:" % i
      print cmd
      print "\nStdout:"
      print output.stdout
      print "\nStderr:"
      print output.stderr
      print "\nExit code: %d" % output.exit_code
    else:
      raise Exception("Test executable failed to list the tests.")

    tests = []
    test_case = ''
    for line in output.stdout.splitlines():
      test_desc = line.strip().split()[0]
      if test_desc.endswith('.'):
        test_case = test_desc
      elif test_case and test_desc:
        test_path = test_case + test_desc
        tests.append(self._create_test(test_path))
    tests.sort(key=lambda t: t.path)
    return tests

  def _create_test(self, path):
    return super(GoogleTestSuite, self)._create_test(path, shell=self.name)

  def _test_class(self):
    return GoogleTestCase

  def _VariantGeneratorFactory(self):
    return StandardVariantGenerator


class GoogleTestCase(TestCase):
  def __init__(self, suite, path, name, shell):
    super(GoogleTestCase, self).__init__(suite, path, name)
    self._shell = shell

  def _copy(self):
    return self.__class__(self.suite, self.path, self.name, self._shell)

  def _get_cmd_params(self, ctx):
    return (
        self._get_files_params(ctx) +
        self._get_extra_flags(ctx) +
        self._get_user_flags() +
        self._get_statusfile_flags() +
        ["--gtest_filter=" + self.path] +
        ["--gtest_random_seed=%s" % ctx.random_seed] +
        ["--gtest_print_time=0"] +
        self._get_mode_flags(ctx) +
        self._get_source_flags()
    )

  def _get_shell(self):
    return self._shell


def GetSuite(name, root):
  return GoogleTestSuite(name, root)
