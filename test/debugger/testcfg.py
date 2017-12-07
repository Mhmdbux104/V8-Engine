# Copyright 2016 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os
import re

from testrunner.local import testsuite
from testrunner.objects.testcase import TestCase

FILES_PATTERN = re.compile(r"//\s+Files:(.*)")
MODULE_PATTERN = re.compile(r"^// MODULE$", flags=re.MULTILINE)

class DebuggerTestSuite(testsuite.TestSuite):
  def ListTests(self, context):
    tests = []
    for dirname, dirs, files in os.walk(self.root):
      for dotted in [x for x in dirs if x.startswith('.')]:
        dirs.remove(dotted)
      dirs.sort()
      files.sort()
      for filename in files:
        if (filename.endswith(".js") and filename != "test-api.js"):
          fullpath = os.path.join(dirname, filename)
          relpath = fullpath[len(self.root) + 1 : -3]
          testname = relpath.replace(os.path.sep, "/")
          test = self._create_test(testname)
          tests.append(test)
    return tests

  def _create_test(self, path):
    return super(DebuggerTestSuite, self)._create_test(path, root=self.root)

  def _test_class(self):
    return DebuggerTestCase


class DebuggerTestCase(TestCase):
  def __init__(self, suite, path, name, root):
    super(DebuggerTestCase, self).__init__(suite, path, name)
    self.root = root

    # precomputed
    self._source_files = None
    self._source_flags = None

  def precompute(self):
    source = self._get_source()
    self._source_files = self._parse_source_files(source)
    self._source_flags = self._parse_source_flags(source)

  def _copy(self):
    copy = self.__class__(self.suite, self.path, self.name, self.root)
    copy._source_files = self._source_files
    copy._source_flags = self._source_flags
    return copy

  def _parse_source_files(self, source):
    files_list = []  # List of file names to append to command arguments.
    files_match = FILES_PATTERN.search(source);
    # Accept several lines of 'Files:'.
    while True:
      if files_match:
        files_list += files_match.group(1).strip().split()
        files_match = FILES_PATTERN.search(source, files_match.end())
      else:
        break

    files = []
    files.append(os.path.normpath(os.path.join(
        self.root, "..", "mjsunit", "mjsunit.js")))
    files.append(os.path.join(self.root, "test-api.js"))
    files.extend([ os.path.normpath(os.path.join(self.root, '..', '..', f))
                  for f in files_list ])
    if MODULE_PATTERN.search(source):
      files.append("--module")
    files.append(os.path.join(self.root, self.path + self._get_suffix()))
    return files

  def _get_cmd_params(self, ctx):
    return (
        self._get_files_params(ctx) +
        self._get_extra_flags(ctx) +
        self._get_user_flags() +
        self._get_statusfile_flags() +
        ['--enable-inspector', '--allow-natives-syntax'] +
        self._get_mode_flags(ctx) +
        self._get_source_flags()
    )

  def _get_files_params(self, ctx):
    files = self._source_files
    if ctx.isolates:
      files = files + ['--isolate'] + files
    return files

  def _get_source_flags(self):
    return self._source_flags

  def _get_source(self):
    filename = os.path.join(self.root, self.path + self._get_suffix())
    with open(filename) as f:
      return f.read()


def GetSuite(name, root):
  return DebuggerTestSuite(name, root)
