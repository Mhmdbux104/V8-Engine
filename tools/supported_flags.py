#!/usr/bin/env python3
# Copyright 2023 the V8 project authors.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import ast
import itertools
import json
import re

from pathlib import Path

BASE_DIR = Path(__file__).parents[1]
FLAG_DEFINITIONS = BASE_DIR / 'src' / 'flags' / 'flag-definitions.h'
WASM_FEATURE_FLAGS = BASE_DIR / 'src' / 'wasm' / 'wasm-feature-flags.h'
TRIALS_FILE = BASE_DIR / 'tools' / 'clusterfuzz' / 'trials' / 'clusterfuzz_trials_config.json'
FUZZER_FILE = BASE_DIR / 'tools' / 'testrunner' / 'testproc' / 'fuzzer.py'
EXPERIMENTS_FILE = BASE_DIR / 'tools' / 'clusterfuzz' / 'foozzie' / 'v8_fuzz_flags.json'


WASM_FLAGS_RE = re.compile(r'^  V\(\s*([^,]+),', re.M)

BOOL_FLAG_DEFINES = [
  'DEFINE_BOOL',
  'DEFINE_PERF_PROF_BOOL',
  'DEFINE_BOOL_READONLY',
  'DEFINE_DEBUG_BOOL',
  'DEFINE_EXPERIMENTAL_FEATURE',
  '  V',
]

BOOL_FLAG_PATTERN = '|'.join([f'(?:{f})' for f in BOOL_FLAG_DEFINES])
BOOL_FLAGS_RE = re.compile(f'^(?:{BOOL_FLAG_PATTERN})\\(\\s*([^,]+),', re.M)

OTHER_FLAG_DEFINES = [
  'DEFINE_INT',
  'DEFINE_UINT',
  'DEFINE_UINT_READONLY',
  'DEFINE_UINT64',
  'DEFINE_FLOAT',
  'DEFINE_SIZE_T',
  'DEFINE_STRING',
  'DEFINE_ALIAS_BOOL',
  'DEFINE_ALIAS_INT',
  'DEFINE_ALIAS_FLOAT',
  'DEFINE_ALIAS_SIZE_T',
  'DEFINE_ALIAS_STRING',
]

OTHER_FLAG_PATTERN = '|'.join([f'(?:{f})' for f in OTHER_FLAG_DEFINES])
OTHER_FLAGS_RE = re.compile(f'^(?:{OTHER_FLAG_PATTERN})\\(\\s*([^,]+),', re.M)

def get_supported_flags():

  bool_flags = []
  other_flags = []

  with open(FLAG_DEFINITIONS) as f:
    content = f.read()
  bool_flags.extend(BOOL_FLAGS_RE.findall(content))
  other_flags.extend(OTHER_FLAGS_RE.findall(content))

  with open(WASM_FEATURE_FLAGS) as f:
    content = f.read()
  flags = WASM_FLAGS_RE.findall(content)
  bool_flags.extend(['experimental_wasm_' + f for f in flags])

  bool_flags = [f.replace('_', '-') for f in bool_flags]
  other_flags = [f.replace('_', '-') for f in other_flags]

  negated_bool_flags = [f'--no{f}' for f in bool_flags]
  more_negated_bool_flags = [f'--no-{f}' for f in bool_flags]
  bool_flags = [f'--{f}' for f in bool_flags]
  other_flags = [f'--{f}' for f in other_flags]
  return sorted(
      bool_flags + negated_bool_flags + more_negated_bool_flags + other_flags)


flags = set(get_supported_flags())

with open(TRIALS_FILE) as f:
  trials = json.load(f)

for trial in trials:
  flag = trial['app_args'].replace('_', '-')
  if '=' in flag:
    flag = flag.split('=')[0]
  if flag not in flags:
    print(trial)

with open(FUZZER_FILE) as f:
  content = f.read()
  match = re.search(r'EXTRA_FLAGS = (\[[^\]]*\])', content, re.M)
  data = ast.literal_eval(match.group(1))

for prob, flag in data:
  flag = flag.replace('_', '-')
  if '=' in flag:
    flag = flag.split('=')[0]
  if flag not in flags:
    print(flag)

with open(EXPERIMENTS_FILE) as f:
  data = json.load(f)

all_flags = itertools.chain(*[flag.split() for prob, flag in data])
  
for flag in all_flags:
  flag = flag.replace('_', '-')
  if '=' in flag:
    flag = flag.split('=')[0]
  if flag not in flags:
    print(flag)


#print(get_supported_flags())