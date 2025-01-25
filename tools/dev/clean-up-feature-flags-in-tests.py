#!/usr/bin/env python3

# Copyright 2025 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.

import subprocess
import argparse
import os
import json
import re
import sys
from pathlib import Path

TEST_ROOT = Path(__file__).absolute().parent.parent.parent / 'test'
TEST_SUITES = [
    'mjsunit', 'debugger', 'inspector', 'message', 'js-perf-test', 'webkit'
]
TEST_EXTENSIONS = ('.js', '.mjs')
HAS_FLAGS_RE = re.compile("//\s*Flags:.*\n")
EXTRACT_FLAGS_RE = re.compile("//\s*Flags:\s+((--[A-z0-9-_]+\s*)+).*")

parser = argparse.ArgumentParser()
parser.add_argument(
    '--outdir', required=True, type=Path, help='build directory with d8')
args = parser.parse_args()

D8 = os.path.join(args.outdir, 'd8')


def raw_flags_to_cli_flags(raw_flags):
  return [f'--{flag}' for flag in raw_flags
         ] + [f"--{flag.replace('_', '-')}" for flag in raw_flags]


def get_feature_flags():
  p = subprocess.run([D8, '--print-js-feature-flags-json'],
                     stdin=subprocess.PIPE,
                     stdout=subprocess.PIPE,
                     stderr=subprocess.PIPE)
  raw_flags = json.loads(p.stdout)
  return {key: raw_flags_to_cli_flags(val) for key, val in raw_flags.items()}


def clean_up_staged_feature_flags(contents, staged_flags, staging_flag):
  # Replace feature flags that are now staged to staging_flag.
  #
  # Returns a (bool, string) pair, where the bool says whether the contents
  # changed because some in-progress flags were replaced with staging_flag.

  if not re.search(HAS_FLAGS_RE, contents):
    return (False, contents)

  emitted_staging_flag = False
  cleaned_contents = []
  for line in contents.splitlines():
    match = re.search(EXTRACT_FLAGS_RE, line)
    if match:
      actual_flags_list = match.group(1).split()
      actual_flags = set(actual_flags_list)
      # Remove staged flags from the list of actual flags.
      inprogress_flags = actual_flags - staged_flags
      inprogress_flags_list = list(inprogress_flags)
      # If the set subtraction above removed some flags, output the new list.
      # Only emit the staging flag once per file.
      if len(inprogress_flags) != len(actual_flags):
        if not emitted_staging_flag:
          inprogress_flags_list.append(staging_flag)
          emitted_staging_flag = True
        if len(inprogress_flags_list) > 0:
          cleaned_contents.append(
              f"// Flags: {' '.join(inprogress_flags_list)}")
      else:
        cleaned_contents.append(line)
    else:
      cleaned_contents.append(line)

  if not emitted_staging_flag:
    return (False, contents)
  else:
    return (True, "\n".join(cleaned_contents) + "\n")


if __name__ == '__main__':
  flags = get_feature_flags()
  staged_flags_set = set(flags['staged'])
  #print(flags)

  # Walk test files.
  for suite_dir in TEST_SUITES:
    suite_path = TEST_ROOT / suite_dir
    for dirname, dirs, files in os.walk(suite_path, followlinks=True):
      for filename in files:
        if not filename.endswith(TEST_EXTENSIONS):
          continue
        abspath = Path(dirname) / filename
        with open(abspath, 'rb') as fh:
          contents = fh.read().decode('ISO-8859-1')
          contents_changed, contents = clean_up_staged_feature_flags(
              contents, staged_flags_set, '--js-staging')
        if contents_changed:
          with open(abspath, 'w', encoding='ISO-8859-1') as fh:
            fh.write(contents)
          print(f"Changed flags in {abspath}")

  sys.exit(0)
