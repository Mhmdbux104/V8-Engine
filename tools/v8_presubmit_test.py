#!#!/usr/bin/env python
# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import unittest

import tempfile

from v8_presubmit import FileContentsCache, CacheUnchangedFiles

class FileContentsCacheTest(unittest.TestCase):
  def setUp(self):
    self.cache_file_path = tempfile.mktemp()

    cache = FileContentsCache(self.cache_file_path)

    cache.Load()

    def generate_file():
      file_name = tempfile.mktemp()

      with open(file_name, "w") as f:
        f.write(file_name)

      return file_name


    self.target_files = [generate_file() for _ in range(2)]

    unchanged_files = cache.FilterUnchangedFiles(self.target_files)

    assert len(unchanged_files) == 2

    cache.Save()

  def testCachesFiles(self):
    # Cache using a temporary file
    cache = FileContentsCache(self.cache_file_path)

    cache.Load()

    modified_file = self.target_files[0]
    with open(modified_file, "w") as f:
      f.write("modification")

    changed_files = cache.FilterUnchangedFiles(self.target_files)

    assert changed_files == [modified_file]

  def testUnchangedFilesCacheDecorator(self):

    @CacheUnchangedFiles(self.cache_file_path)
    def OperateOnUnchangedFiles(self, files):
      assert files == []

      return []

    OperateOnUnchangedFiles("self", self.target_files)

    # TODO test cache modifications
    modified_file = self.target_files[0]
    with open(modified_file, "w") as f:
      f.write("modification")

    @CacheUnchangedFiles(self.cache_file_path)
    def OperateOnChangedFiles(self, files):
      assert files == [modified_file]

      return files

    OperateOnChangedFiles("self", self.target_files)


if __name__ == '__main__':
  unittest.main()
