# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os

from testrunner.local import command
from testrunner.local import utils
from testrunner.local import testsuite
from testrunner.objects import testcase


class VariantsGenerator(testsuite.VariantsGenerator):
  def _get_variants(self, test):
    return self._standard_variant


class TestLoader(testsuite.TestLoader):
  def _list_test_filenames(self):
    if getattr(self, '_file_cache', None):
      return self._file_cache

    shell = os.path.abspath(
      os.path.join(self.test_config.shell_dir, "bin", "run_v8_unittests"))
    if utils.IsWindows():
      shell += ".exe"

    output = None
    for i in range(3): # Try 3 times in case of errors.
      cmd = command.Command(
        cmd_prefix=self.test_config.command_prefix,
        shell=shell,
        args=['--child-arg=--gtest_list_tests'])
      output = cmd.execute()
      if output.exit_code == 0:
        break

      print("Test executable failed to list the tests (try %d).\n\nCmd:" % i)
      print(cmd)
      print("\nStdout:")
      print(output.stdout)
      print("\nStderr:")
      print(output.stderr)
      print("\nExit code: %d" % output.exit_code)
    else:
      raise Exception("Test executable failed to list the tests.")

    # TODO create an ExecutableTestLoader for refactoring this similar to
    # JSTestLoader.
    test_names = []
    test_case = ''
    for line in output.stdout.splitlines():
      if line.startswith('['):
        continue
      space = line.startswith(' ')
      test_desc = line.strip().split()[0]
      if test_desc.endswith('.'):
        test_case = test_desc
      elif test_case and test_desc and space:
        test_names.append(test_case + test_desc)

    self._file_cache = sorted(test_names)
    return self._file_cache


class TestSuite(testsuite.TestSuite):
  def _test_loader_class(self):
    return TestLoader

  def _test_class(self):
    return TestCase

  def _variants_gen_class(self):
    return VariantsGenerator


class FuchsiaCommand():
  def __init__(self, name):
    self.name = name

  def execute(self):
    return self.name


class TestCase(testcase.TestCase):

  def get_command(self):
    return FuchsiaCommand(self.path)

  def _get_cmd_params(self):
    return (
        ["--child-arg=--gtest_filter=%s" % self.path] +
        ["--child-arg=--gtest_random_seed=%s" % self.random_seed] +
        ["--child-arg=--gtest_print_time=0"]
    )

  def get_shell(self):
    return  os.path.join("bin", "run_v8_unittests")


def GetSuite(*args, **kwargs):
  return TestSuite(*args, **kwargs)
