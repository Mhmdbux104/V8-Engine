#!/usr/bin/env python3
# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from pathlib import Path

import collections
import os
import re
import tempfile
import textwrap
import unittest

import gcmole

TESTDATA_PATH = os.path.join(
    os.path.dirname(os.path.abspath(__file__)), 'testdata', 'v8')

Options = collections.namedtuple('Options', ['v8_root_dir', 'v8_target_cpu'])


def abs_test_file(f):
  return Path(os.path.join(TESTDATA_PATH, f))


class FilesTest(unittest.TestCase):

  def testFileList_for_testing(self):
    options = Options(Path(TESTDATA_PATH), 'x64')
    self.assertEqual(
        gcmole.build_file_list(options, True),
        list(map(abs_test_file, ['tools/gcmole/gcmole-test.cc'])))

  def testFileList_x64(self):
    options = Options(Path(TESTDATA_PATH), 'x64')
    expected = [
        'file1.cc',
        'file2.cc',
        'x64/file1.cc',
        'x64/file2.cc',
        'file3.cc',
        'file4.cc',
        'test/cctest/test-x64-file1.cc',
        'test/cctest/test-x64-file2.cc',
    ]
    self.assertEqual(
        gcmole.build_file_list(options, False),
        list(map(abs_test_file, expected)))

  def testFileList_arm(self):
    options = Options(Path(TESTDATA_PATH), 'arm')
    expected = [
        'file1.cc',
        'file2.cc',
        'file3.cc',
        'file4.cc',
        'arm/file1.cc',
        'arm/file2.cc',
    ]
    self.assertEqual(
        gcmole.build_file_list(options, False),
        list(map(abs_test_file, expected)))


def map_short_names(name):
  """Convenience mapping to keep test data dense and readable."""
  if name == 'G':
    return 'Foo,NowCollectAllTheGarbage'
  if name == 'S':
    return 'Bar,SafepointSlowPath'
  if name == 'W':
    return 'Baz,WriteField'
  return name


CALLERS_RE = re.compile(r'(\w+)\s*->\s*(.*)')

class OutputLines():

  def __init__(self, *callee_list):
    """Construct a test data placeholder for output lines of one invocation of
    the GCMole plugin.

    Args:
        callee_list: Strings, each containing a caller/calle relationship
            formatted as "A -> B C", meaning A calls B and C. The letters
            G and S are reserved below as placeholders for GC methods.
            Methods not calling anything are formatted as "A ->".
    """
    self.callee_list = callee_list

  def lines(self):
    result = []
    for str_rep in self.callee_list:
      match = CALLERS_RE.match(str_rep)
      assert match
      result.append(map_short_names(match.group(1)))
      for callee in (match.group(2) or '').split():
        result.append('\t' + map_short_names(callee))
    return result

  def __str__(self):
    return '[' + ','.join(self.callee_list) + ']'


class SuspectCollectorTest(unittest.TestCase):

  def create_collector(self, outputs):
    Options = collections.namedtuple('OptionsForCollector', ['allowlist'])
    options = Options(True)
    collector = gcmole.GCSuspectsCollector(options)
    for output in outputs:
      collector.parse(output.lines())
    collector.propagate()
    return collector

  def check_collector(self, expected_gc, expected_gc_caused, outputs):
    """Verify the GCSuspectsCollector propagation and outputs against test
    data.

    Args:
      expected_gc: Mapping as expected by GCSuspectsCollector.gc with shortened
          function names (G and S for GC and Safepoint).
      expected_gc_caused: Mapping as expected by GCSuspectsCollector.gc_caused
          with shortened function names (G and S for GC and Safepoint).
      outputs: List of OutputLines object simulating the lines returned by the
          GCMole plugin in drop-callees mode.
    """
    collector = self.create_collector(outputs)

    # Expand shortened test data and check expected data structures.
    expected_gc = dict((map_short_names(k), v) for k, v in expected_gc.items())
    self.assertDictEqual(collector.gc, expected_gc)
    expected_gc_caused = dict(
        (map_short_names(k), set(map(map_short_names, v)))
        for k, v in expected_gc_caused.items())
    self.assertDictEqual(collector.gc_caused, expected_gc_caused)

  def run_test_batch(self, *data):
    for expected_gc, expected_gc_caused, outputs in data:
      with self.subTest(f'Testing {" ".join(map(str, outputs))}'):
        self.check_collector(expected_gc, expected_gc_caused, outputs)

  def testNoGC(self):
    self.run_test_batch(
        ({}, {}, [OutputLines()]),
        ({}, {}, [OutputLines('A ->')]),
        ({}, {}, [OutputLines('A ->', 'B ->')]),
        ({}, {}, [OutputLines('A -> B C')]),
        ({}, {}, [OutputLines('A -> B', 'B -> C')]),
        ({}, {}, [OutputLines('A -> B C', 'B -> D', 'D -> A', 'C ->')]),
        ({}, {}, [OutputLines('A ->'), OutputLines('B ->')]),
        ({}, {}, [OutputLines('A -> B'), OutputLines('B -> C')]),
        ({}, {}, [OutputLines('A -> B C'),
                  OutputLines('B -> D', 'D -> A'),
                  OutputLines('C ->')]),
    )

  def testGCOneFile(self):
    self.run_test_batch(
        (
            {'G': True},
            {'G': ['<GC>']},
            [OutputLines('G ->')],
        ),
        (
            {'G': True, 'A': True},
            {'A': ['G'], 'G': ['<GC>']},
            [OutputLines('A -> G')],
        ),
        (
            {'G': True, 'A': True, 'B': True},
            {'B': ['A'], 'A': ['G'], 'G': ['<GC>']},
            [OutputLines('A -> G', 'B -> A')],
        ),
        (
            {'G': True, 'A': True, 'B': True},
            {'B': ['A'], 'A': ['G'], 'G': ['<GC>']},
            [OutputLines('B -> A', 'A -> G')],
        ),
        (
            {'G': True, 'A': True, 'C': True},
            {'C': ['A'], 'A': ['G'], 'G': ['<GC>']},
            [OutputLines('A -> B G', 'B ->', 'C -> B A')],
        ),
        (
            {'G': True, 'A': True, 'B': True, 'C': True, 'D': True},
            {'C': ['A'], 'A': ['G'], 'B': ['A'], 'D': ['B', 'C'],
             'G': ['<GC>']},
            [OutputLines('A -> G', 'B -> A', 'C -> A', 'D -> B C')],
        ),
    )

  def testAllowListOneFile(self):
    self.run_test_batch(
        (
            {'W': False}, {},
            [OutputLines('W ->')],
        ),
        (
            {'G': True, 'W': False},
            {'W': ['G'], 'G': ['<GC>']},
            [OutputLines('W -> G')],
        ),
        (
            {'G': True, 'W': False, 'A': True, 'D': True},
            {'A': ['G'], 'W': ['A'], 'D': ['A'], 'G': ['<GC>']},
            [OutputLines('A -> G', 'W -> A B', 'D ->A B', 'E -> W')],
        ),
    )

  def testSafepointOneFile(self):
    self.run_test_batch(
        (
            {'S': True},
            {'S': ['<Safepoint>']},
            [OutputLines('S ->')],
        ),
        (
            {'S': True, 'A': True, 'B': True},
            {'B': ['A'], 'A': ['S'], 'S': ['<Safepoint>']},
            [OutputLines('B -> A', 'A -> S')],
        ),
    )

  def testCombinedOneFile(self):
    self.run_test_batch(
        (
            {'S': True, 'G': True},
            {'S': ['<Safepoint>'], 'G': ['<GC>']},
            [OutputLines('S ->', 'G ->')],
        ),
        (
            {'G': True, 'S': True, 'A': True, 'B': True},
            {'B': ['S'], 'A': ['G'], 'S': ['<Safepoint>'], 'G': ['<GC>']},
            [OutputLines('A -> G', 'B -> S')],
        ),
        (
            {'G': True, 'S': True, 'A': True, 'B': True, 'C': True},
            {'B': ['S'], 'A': ['G'], 'C': ['A', 'B'], 'S': ['<Safepoint>'],
             'G': ['<GC>']},
            [OutputLines('A -> G', 'B -> S', 'C -> D A B')],
        ),
    )

  def testCombinedMoreFiles(self):
    self.run_test_batch(
        (
            {'G': True, 'S': True, 'A': True, 'B': True},
            {'B': ['S'], 'A': ['G'], 'S': ['<Safepoint>'], 'G': ['<GC>']},
            [OutputLines('A -> G'), OutputLines('B -> S')],
        ),
        (
            {'G': True, 'S': True, 'A': True, 'B': True, 'C': True},
            {'B': ['S'], 'A': ['G'], 'C': ['A', 'B'], 'S': ['<Safepoint>'],
             'G': ['<GC>']},
            [OutputLines('A -> G'), OutputLines('B -> S'),
             OutputLines('C -> D A B')],
        ),
    )

  def testWriteGCMoleResults(self):
    temp_dir = Path(tempfile.mkdtemp('gcmole_test'))
    Options = collections.namedtuple('OptionsForWriting', ['v8_target_cpu'])
    collector = self.create_collector(
        [OutputLines('A -> G'), OutputLines('B -> S')])
    gcmole.write_gcmole_results(collector, Options('x64'), temp_dir)

    gcsuspects_expected = textwrap.dedent("""\
      Foo,NowCollectAllTheGarbage
      Bar,SafepointSlowPath
      A
      B
    """)

    with open(os.path.join(temp_dir, 'gcsuspects')) as f:
      self.assertEqual(f.read(), gcsuspects_expected)

    gccauses_expected = textwrap.dedent("""
      Foo,NowCollectAllTheGarbage
      start,nested
      <GC>
      end,nested
      Bar,SafepointSlowPath
      start,nested
      <Safepoint>
      end,nested
      A
      start,nested
      Foo,NowCollectAllTheGarbage
      end,nested
      B
      start,nested
      Bar,SafepointSlowPath
      end,nested
    """).strip()

    with open(os.path.join(temp_dir, 'gccauses')) as f:
      self.assertEqual(f.read().strip(), gccauses_expected)

if __name__ == '__main__':
  unittest.main()
