#!/usr/bin/env python3
#
# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""List the fuzzers within a fuzztest and confirm they match what we expect.
Invoked by GN from fuzzer_test.gni.
"""

import argparse
import os
import re
import shutil
import stat
import subprocess
import sys

from pathlib import Path


# Set up path to be able to import action_helpers
BASE_DIR = Path(__file__).absolute().parent.parent.parent
sys.path.append(str(BASE_DIR / 'build'))
import action_helpers


# This is an arbitrary safeguard. If we run into it, just double it.
MAX_FUZZTESTS = 100

WRAPPER_TEMPLATE = """
#!/bin/sh
BINARY_DIR="$(cd "${0%%/*}"/..; pwd)"
cd $BINARY_DIR
exec $BINARY_DIR/v8_unittests $@ --fuzz=%s
""".strip()

FUZZER_NAME_RE = re.compile(r'^\w+\.\w+$')


def create_arg_parse():
  """Creates an argparse.ArgumentParser instance."""
  parser = argparse.ArgumentParser(description='Generate fuzztest fuzzers.')
  parser.add_argument(
      '--executable', help='Executable to interrogate for present fuzztests.',
      required=True,
  )
  parser.add_argument(
      '--fuzz-test-dir',
      help='Path to a build output subdirectory where to put fuzz tests. '
           'Will be purged on each run.',
      required=True,
  )
  parser.add_argument(
      '--output',
      help='Path to the output stamp file.',
      required=True,
  )
  return parser


def list_fuzz_tests(executable):
  env = os.environ
  env['ASAN_OPTIONS'] = 'detect_odr_violation=0'
  test_list = subprocess.check_output(
    [executable, '--list_fuzz_tests'], env=env,
  ).decode('utf-8')
  return sorted(set(re.findall('Fuzz test: (.*)', test_list)))


def fuzz_test_to_file_name(test):
  assert FUZZER_NAME_RE.match(test)
  fuzztest_name = re.sub(r'(f|F)uzz(t|T)est', '', test)
  fuzztest_name = re.sub(r'\.', ' ', test)
  fuzztest_name = re.sub('([A-Z]+)', r' \1', fuzztest_name)
  fuzztest_name = re.sub('([A-Z][a-z]+)', r' \1', fuzztest_name)
  splitted = fuzztest_name.split()
  splitted = map(str.lower, splitted)
  splitted = filter(bool, splitted)
  return '_'.join(splitted) + '_fuzztest'


def main():
  parser = create_arg_parse()
  args = parser.parse_args()

  fuzz_test_dir = Path(args.fuzz_test_dir)
  shutil.rmtree(fuzz_test_dir, ignore_errors=True)
  fuzz_test_dir.mkdir(exist_ok=True)

  fuzz_tests = list_fuzz_tests(args.executable)
  assert len(fuzz_tests) <= MAX_FUZZTESTS

  for test_name in fuzz_tests:
    fuzztest_path = fuzz_test_dir / fuzz_test_to_file_name(test_name)
    with action_helpers.atomic_output(fuzztest_path) as f:
      f.write((WRAPPER_TEMPLATE % test_name).encode('utf-8'))

    # Make the wrapper world-executable.
    st = os.stat(fuzztest_path)
    m = st.st_mode
    os.chmod(fuzztest_path, m | stat.S_IXUSR | stat.S_IXGRP |stat.S_IXOTH)

  with action_helpers.atomic_output(args.output) as output:
    output.write('\n'.join(fuzz_tests).encode('utf-8'))


if __name__ == '__main__':
  main()
