# Copyright 2018 The V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import os
import re

from testrunner.local import testsuite
from testrunner.objects import testcase
from testrunner.outproc import base as outproc


FILES_PATTERN = re.compile(r"//\s+Files:(.*)")
SELF_SCRIPT_PATTERN = re.compile(r"//\s+Env: TEST_FILE_NAME")
LOAD_PATTERN = re.compile(
    r'WScript\.LoadScriptFile\((?:\'|")([^\'"]+)(?:\'|")')

class TestSuite(testsuite.TestSuite):
  def __init__(self, *args, **kwargs):
    super(TestSuite, self).__init__(*args, **kwargs)
    self.testroot = os.path.join(self.root, 'data')

  def ListTests(self):
    tests = []
    for dirname, dirs, files in os.walk(self.testroot):
      for dotted in [x for x in dirs if x.startswith('.')]:
        dirs.remove(dotted)
      #if 'resources' in dirs:
      #  dirs.remove('resources')

      dirs.sort()
      files.sort()
      for filename in files:
        if filename.endswith(".js"):
          fullpath = os.path.join(dirname, filename)
          relpath = fullpath[len(self.testroot) + 1 : -3]
          testname = relpath.replace(os.path.sep, "/")
          test = self._create_test(testname)
          tests.append(test)
    return tests

  def _test_class(self):
    return TestCase


class TestCase(testcase.D8TestCase):
  def __init__(self, *args, **kwargs):
    super(TestCase, self).__init__(*args, **kwargs)

    source = self.get_source()
    self._source_files = self._parse_source_files(source)
    #self._source_flags = self._parse_source_flags(source)

    self._negative = False
    baseline_file = os.path.join(self.suite.testroot, self.path + '.baseline')
    if os.path.isfile(baseline_file):
      if os.stat(baseline_file).st_size < 100000:
        with open(baseline_file) as f:
          if re.search(r'\w+Error: .+', f.read()):
            self._negative = True

  def _parse_source_files(self, source):
    files = [os.path.join(self.suite.root, 'chakracore.js')]

    test_dir = os.path.dirname(os.path.join(self.suite.testroot, self.path))

    LOAD_PATTERN.search(source)
    match = LOAD_PATTERN.search(source);
    while True:
      if match:
        file = match.group(1).strip().replace('\\', '/')
        file = os.path.normpath(os.path.join(test_dir, file))
        files.append(file)
        match = LOAD_PATTERN.search(source, match.end())
      else:
        break
    testfilename = os.path.join(self.suite.testroot, self.path + self._get_suffix())
    #files.append(os.path.join(self.suite.root, "resources/standalone-pre.js"))
    files.append(testfilename)
    #files.append(os.path.join(self.suite.root, "resources/standalone-post.js"))
    return files

  def _get_files_params(self):
    files = self._source_files
    if self._test_config.isolates:
      files = files + ['--isolate'] + files
    return files

  def _get_source_flags(self):
    return []

  def _get_source_path(self):
    return os.path.join(self.suite.testroot, self.path + self._get_suffix())

  @property
  def output_proc(self):
    if self._negative:
      if self.expected_outcomes is outproc.OUTCOMES_PASS:
        return outproc.DEFAULT_NEGATIVE
      else:
        return outproc.Negative(self.expected_outcomes)
    return super(TestCase, self).output_proc


  #@property
  #def output_proc(self):
  #  return webkit.OutProc(
  #      self.expected_outcomes,
  #      os.path.join(self.suite.root, self.path) + '-expected.txt')


def GetSuite(*args, **kwargs):
  return TestSuite(*args, **kwargs)
