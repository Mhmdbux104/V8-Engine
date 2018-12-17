#!#!/usr/bin/env python
# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import tempfile
import unittest

from ..v8_presubmit import FileContentsCache, CacheableSourceFileProcessor


class FileContentsCacheTest(unittest.TestCase):
  def setUp(self):
    _, self.cache_file_path = tempfile.mkstemp()
    cache = FileContentsCache(self.cache_file_path)
    cache.Load()

    def generate_file():
      _, file_name = tempfile.mkstemp()
      with open(file_name, "w") as f:
        f.write(file_name)

      return file_name

    self.target_files = [generate_file() for _ in range(2)]
    unchanged_files = cache.FilterUnchangedFiles(self.target_files)
    assert len(unchanged_files) == 2
    cache.Save()

  def testCachesFiles(self):
    cache = FileContentsCache(self.cache_file_path)
    cache.Load()
    modified_file = self.target_files[0]
    with open(modified_file, "w") as f:
      f.write("modification")

    changed_files = cache.FilterUnchangedFiles(self.target_files)
    assert changed_files == [modified_file]

  def testCacheableSourceFileProcessor(self):
    class cachedProcessor(CacheableSourceFileProcessor):
      def __init__(self, cache_file_path=None):
        self.use_cache = True
        self.cache_file_path = cache_file_path

      def ProcessFilesWithoutCaching(self, files):
        assert files == []
        return []

    cached_processor = cachedProcessor(
      cache_file_path=self.cache_file_path,
    )
    cached_processor.ProcessFiles(self.target_files)

  def testCacheableSourceFileProcessorWithModifications(self):
    modified_file = self.target_files[0]
    with open(modified_file, "w") as f:
      f.write("modification")

    class cachedProcessor(CacheableSourceFileProcessor):
      def __init__(self, cache_file_path=None):
        self.use_cache = True
        self.cache_file_path = cache_file_path

      def ProcessFilesWithoutCaching(self, files):
        assert files == [modified_file]
        return []

    cached_processor = cachedProcessor(
      cache_file_path=self.cache_file_path,
    )
    cached_processor.ProcessFiles(self.target_files)

if __name__ == '__main__':
  unittest.main()
