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


GC = 'Foo,NowCollectAllTheGarbage'
SP = 'Bar,SafepointSlowPath'
WF = 'Baz,WriteField'

CALLERS_RE = re.compile(r'([\w,]+)\s*->\s*(.*)')

class OutputLines():

  def __init__(self, *callee_list):
    """Construct a test data placeholder for output lines of one invocation of
    the GCMole plugin.

    Args:
        callee_list: Strings, each containing a caller/calle relationship
            formatted as "A -> B C", meaning A calls B and C. For GC,
            Safepoint and a allow-listed function use GC, SP and WP
            constants above respectivly.
            Methods not calling anything are formatted as "A ->".
    """
    self.callee_list = callee_list

  def lines(self):
    result = []
    for str_rep in self.callee_list:
      match = CALLERS_RE.match(str_rep)
      assert match
      result.append(match.group(1))
      for callee in (match.group(2) or '').split():
        result.append('\t' + callee)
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

  def run_test_batch(self, *data):
    """Verify the GCSuspectsCollector propagation and outputs against test
    data.

    Args:
      data: Varargs of tuples consisting of:
        expected_gc: Mapping as expected by GCSuspectsCollector.gc with
          shortened function names (G and S for GC and Safepoint).
        expected_gc_caused: Mapping as expected by GCSuspectsCollector.gc_caused
          with shortened function names (G and S for GC and Safepoint).
        outputs: List of OutputLines object simulating the lines returned by
          the GCMole plugin in drop-callees mode.
    """
    for expected_gc, expected_gc_caused, outputs in data:
      with self.subTest(f'Testing {" ".join(map(str, outputs))}'):
        collector = self.create_collector(outputs)
        self.assertDictEqual(collector.gc, expected_gc)
        self.assertDictEqual(collector.gc_caused, expected_gc_caused)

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
            {GC: True},
            {GC: {'<GC>'}},
            [OutputLines(f'{GC} ->')],
        ),
        (
            {GC: True, 'A': True},
            {'A': {GC}, GC: {'<GC>'}},
            [OutputLines(f'A -> {GC}')],
        ),
        (
            {GC: True, 'A': True, 'B': True},
            {'B': {'A'}, 'A': {GC}, GC: {'<GC>'}},
            [OutputLines(f'A -> {GC}', 'B -> A')],
        ),
        (
            {GC: True, 'A': True, 'B': True},
            {'B': {'A'}, 'A': {GC}, GC: {'<GC>'}},
            [OutputLines('B -> A', f'A -> {GC}')],
        ),
        (
            {GC: True, 'A': True, 'C': True},
            {'C': {'A'}, 'A': {GC}, GC: {'<GC>'}},
            [OutputLines(f'A -> B {GC}', 'B ->', 'C -> B A')],
        ),
        (
            {GC: True, 'A': True, 'B': True, 'C': True, 'D': True},
            {'C': {'A'}, 'A': {GC}, 'B': {'A'}, 'D': {'B', 'C'},
             GC: {'<GC>'}},
            [OutputLines(f'A -> {GC}', 'B -> A', 'C -> A', 'D -> B C')],
        ),
    )

  def testAllowListOneFile(self):
    self.run_test_batch(
        (
            {WF: False}, {},
            [OutputLines(f'{WF} ->')],
        ),
        (
            {GC: True, WF: False},
            {WF: {GC}, GC: {'<GC>'}},
            [OutputLines(f'{WF} -> {GC}')],
        ),
        (
            {GC: True, WF: False, 'A': True, 'D': True},
            {'A': {GC}, WF: {'A'}, 'D': {'A'}, GC: {'<GC>'}},
            [OutputLines(f'A -> {GC}', f'{WF} -> A B', 'D ->A B', f'E -> {WF}')],
        ),
    )

  def testSafepointOneFile(self):
    self.run_test_batch(
        (
            {SP: True},
            {SP: {'<Safepoint>'}},
            [OutputLines(f'{SP} ->')],
        ),
        (
            {SP: True, 'A': True, 'B': True},
            {'B': {'A'}, 'A': {SP}, SP: {'<Safepoint>'}},
            [OutputLines('B -> A', f'A -> {SP}')],
        ),
    )

  def testCombinedOneFile(self):
    self.run_test_batch(
        (
            {SP: True, GC: True},
            {SP: {'<Safepoint>'}, GC: {'<GC>'}},
            [OutputLines(f'{GC} ->', f'{SP} ->')],
        ),
        (
            {GC: True, SP: True, 'A': True, 'B': True},
            {'B': {SP}, 'A': {GC}, SP: {'<Safepoint>'}, GC: {'<GC>'}},
            [OutputLines(f'A -> {GC}', f'B -> {SP}')],
        ),
        (
            {GC: True, SP: True, 'A': True, 'B': True, 'C': True},
            {'B': {SP}, 'A': {GC}, 'C': {'A', 'B'}, SP: {'<Safepoint>'},
             GC: {'<GC>'}},
            [OutputLines(f'A -> {GC}', f'B -> {SP}', 'C -> D A B')],
        ),
    )

  def testCombinedMoreFiles(self):
    self.run_test_batch(
        (
            {GC: True, SP: True, 'A': True, 'B': True},
            {'B': {SP}, 'A': {GC}, SP: {'<Safepoint>'}, GC: {'<GC>'}},
            [OutputLines(f'A -> {GC}'), OutputLines(f'B -> {SP}')],
        ),
        (
            {GC: True, SP: True, 'A': True, 'B': True, 'C': True},
            {'B': {SP}, 'A': {GC}, 'C': {'A', 'B'}, SP: {'<Safepoint>'},
             GC: {'<GC>'}},
            [OutputLines(f'A -> {GC}'), OutputLines(f'B -> {SP}'),
             OutputLines('C -> D A B')],
        ),
    )

  def testWriteGCMoleResults(self):
    temp_dir = Path(tempfile.mkdtemp('gcmole_test'))
    Options = collections.namedtuple('OptionsForWriting', ['v8_target_cpu'])
    collector = self.create_collector(
        [OutputLines(f'A -> {GC}'), OutputLines(f'B -> {SP}')])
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
