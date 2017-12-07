# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os

from testrunner.local import testsuite
from testrunner.objects.testcase import TestCase

class WasmSpecTestSuite(testsuite.TestSuite):
  def ListTests(self, context):
    tests = []
    for dirname, dirs, files in os.walk(self.root):
      for dotted in [x for x in dirs if x.startswith('.')]:
        dirs.remove(dotted)
      for filename in files:
        if (filename.endswith(".js")):
          fullpath = os.path.join(dirname, filename)
          relpath = fullpath[len(self.root) + 1 : -3]
          testname = relpath.replace(os.path.sep, "/")
          test = self._create_test(testname)
          tests.append(test)
    return tests

  def _create_test(self, path):
    return super(WasmSpecTestSuite, self)._create_test(path, root=self.root)

  def _test_class(self):
    return WasmSpecTestCase


class WasmSpecTestCase(TestCase):
  def __init__(self, suite, path, name, root):
    super(WasmSpecTestCase, self).__init__(suite, path, name)
    self.root = root

  def _copy(self):
    return self.__class__(self.suite, self.path, self.name, self.root)

  def _get_files_params(self, ctx):
    return [os.path.join(self.root, self.path + self._get_suffix())]


def GetSuite(name, root):
  return WasmSpecTestSuite(name, root)
