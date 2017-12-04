# Copyright 2016 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os
import re

from testrunner.local import testsuite
from testrunner.objects import testcase

FILES_PATTERN = re.compile(r"//\s+Files:(.*)")
FLAGS_PATTERN = re.compile(r"//\s+Flags:(.*)")
MODULE_PATTERN = re.compile(r"^// MODULE$", flags=re.MULTILINE)

class DebuggerTestSuite(testsuite.TestSuite):

  def __init__(self, name, root):
    super(DebuggerTestSuite, self).__init__(name, root)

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

  def _get_cmd_params(self, test, ctx):
    source = self.GetSourceForTest(test)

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
    files.append(os.path.join(self.root, test.path + self.suffix()))

    if ctx.isolates:
      files += ["--isolate"] + files

    params = (
        files +
        ctx.extra_flags +
        test.user_flags +
        self._get_statusfile_flags(test.name, test.variant) +
        ['--enable-inspector', '--allow-natives-syntax'] +
        ctx.mode_flags +
        self._get_source_flags(test, FLAGS_PATTERN, source))
    env = {}
    return params, {}

  def GetSourceForTest(self, testcase):
    filename = os.path.join(self.root, testcase.path + self.suffix())
    with open(filename) as f:
      return f.read()

def GetSuite(name, root):
  return DebuggerTestSuite(name, root)
