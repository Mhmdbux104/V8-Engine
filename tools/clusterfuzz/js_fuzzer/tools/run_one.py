#!/usr/bin/env python3
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.


"""
Helper script to execute fuzz tests in a single process.

Expects fuzz tests in workdir/output/dir-<dir number>/fuzz-XXX.js.
Expects the <dir number> as single parameter.
"""

import json
import os
import random
import re
import subprocess
import sys

BASE_PATH = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D8 = os.path.join(BASE_PATH, 'workdir', 'app_dir', 'd8')
TEST_CASES = os.path.join(BASE_PATH, 'workdir', 'output')

DEFAULT_FLAGS = '--fuzzing --expose-gc --allow-natives-syntax --debug-code --harmony --disable-abortjs --omit-quit --disable-in-process-stack-traces --invoke-weak-callbacks --enable-slow-asserts --verify-heap'
DEFAULT_FLAGS = DEFAULT_FLAGS.split()

assert os.path.exists(D8)

# Output pattern from foozzie.py when it finds a failure.
FAILURE_RE = re.compile(
    r'# V8 correctness failure.'
    r'# V8 correctness configs: (?P<configs>.*).'
    r'# V8 correctness sources: (?P<source>.*).'
    r'# V8 correctness suppression:.*', re.S)

"""
gcparam:
/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-4.js:1368: ReferenceError: gcparam is not defined
    gcparam('parallelMarkingThresholdMB', 0);
    ^
ReferenceError: gcparam is not defined
    at /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-4.js:1368:5
    at /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-4.js:1370:3

wasm1:
/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-3/fuzz-0.js:3124: CompileError: WebAssembly.Module(): Compiling function #0:"main" failed: function body must end with "end" opcode @+39
    return new WebAssembly.Module(this.toBuffer(debug), options);
           ^
CompileError: WebAssembly.Module(): Compiling function #0:"main" failed: function body must end with "end" opcode @+39
    at WasmModuleBuilder.toModule (/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-3/fuzz-0.js:3124:12)
    at WasmModuleBuilder.instantiate (/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-3/fuzz-0.js:3111:23)
    at /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-3/fuzz-0.js:3417:19

sandbox:
/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-0/fuzz-6.js:963: ReferenceError: Sandbox is not defined
let __v_1 = new DataView(new Sandbox.MemoryView(0, 0x100000000));
                             ^
ReferenceError: Sandbox is not defined
    at /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-0/fuzz-6.js:963:30

Exception:
/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-3.js:306: Failure: expected <-1073741823> found <1>

Stack: MjsUnit*****tionError
    at new MjsUnitAssertionError /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-3.js 58:20
    at fail                      /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-3.js 306:11
    at assertEquals              /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-3.js 407:7
    at                           /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-3.js 1501:1
    throw new MjsUnitAssertionError(() => formatFailureText(expectedText, found, name_opt));
    ^
MjsUnit*****tionError
    at new MjsUnitAssertionError /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-3.js 58:20
    at fail                      /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-3.js 306:11
    at assertEquals              /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-3.js 407:7
    at                           /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-3.js 1501:1

TypeError:
/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-6/fuzz-6.js:1571: TypeError: __v_4.replace is not a function
__v_4.replace(__v_6, 'y');
      ^
TypeError: __v_4.replace is not a function
    at /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-6/fuzz-6.js:1571:7

/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-6/fuzz-6.js:1038: ReferenceError: p is not defined
  return p;
  ^
ReferenceError: p is not defined
    at __f_1 (/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-6/fuzz-6.js:1038:3)
    at __f_1.next (<anonymous>)
    at /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-6/fuzz-6.js:1062:11

1 pending unhandled Promise rejection(s) detected.

super-syntax:
/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-1/fuzz-0.js:1157: SyntaxError: 'super' keyword unexpected here
      super(1, ...__v_9, 3, ...__v_24, 5);
      ^^^^^
SyntaxError: 'super' keyword unexpected here

unary-syntax:
/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-7/fuzz-2.js:2316: SyntaxError: Unary operator used immediately before exponentiation expression. Parenthesis must be used to disambiguate operator precedence
  -2 ** 32, 2 ** 32 + 1, Number.MAX_SAFE_INTEGER, Number.MAX_VALUE];
  ^^^^^
SyntaxError: Unary operator used immediately before exponentiation expression. Parenthesis must be used to disambiguate operator precedence

callstack:
/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-4/fuzz-1.js:3860: RangeError: Maximum call stack size exceeded
  return __v_54 ==
                ^
RangeError: Maximum call stack size exceeded
    at __f_11 (/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-4/fuzz-1.js:3860:17)
    at __f_13 (/usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-4/fuzz-1.js:3876:14)
    at /usr/local/google/home/machenbach/v8/v8/v8/tools/clusterfuzz/js_fuzzer/workdir/output/dir-4/fuzz-1.js:4051:1


"""

assert(len(sys.argv) > 1)
dir_number = int(sys.argv[1])
assert(dir_number >= 0)

test_dir = os.path.join(TEST_CASES, 'dir-%d' % dir_number)
assert os.path.exists(test_dir)

def failure_state(command, stdout):
  source = 'meh'
  if 'ReferenceError: Sandbox is not defined' in stdout:
    source = 'sandbox'
  elif 'ReferenceError: gcparam is not defined' in stdout:
    source = 'gcparam'
  elif 'ReferenceError: drainMicrotasks is not defined' in stdout:
    source = 'drainMicrotasks'
  elif 'ReferenceError: waitForReport is not defined' in stdout:
    source = 'waitForReport'
  elif 'function body must end with' in stdout:
    source = 'wasm1'
  elif 'failed: invalid local index' in stdout:
    source = 'wasm2'
  elif 'SyntaxError: \'super\' keyword unexpected here' in stdout:
    source = 'super-syntax'
  elif 'SyntaxError: Unary operator used immediately before exponentiation expression' in stdout:
    source = 'unary-syntax'
  elif 'RangeError: Maximum call stack size exceeded' in stdout:
    source = 'callstack'
  elif 'TypeError:' in stdout:
    source = 'TypeError'
  elif ': Failure:' in stdout:
    source = 'Exception'

  return dict({'source': source}, command=command)

def random_seed():
  """Returns random, non-zero seed."""
  seed = 0
  while not seed:
    seed = random.SystemRandom().randint(-2147483648, 2147483647)
  return seed

def run(fuzz_file, flag_file):
  """Executes d8 with one fuzz test."""
  flags = []
  if os.path.exists(flag_file):
    with open(flag_file) as f:
      flags = f.read().split(' ')
  args = [D8, '--random-seed=%d' % random_seed()] + DEFAULT_FLAGS + flags + [fuzz_file]
  cmd = ' '.join(args)
  try:
    output = subprocess.check_output(args, stderr=subprocess.PIPE, timeout=10)
    return (cmd, output.decode('utf-8'), 0, 0)
  except subprocess.TimeoutExpired as e:
    return (cmd, '', 0, 1)
  except Exception as e:
    return (cmd, e.output.decode('utf-8'), 1, 0)


def list_tests():
  """Iterates all fuzz tests and corresponding flags in the given base dir."""
  for f in os.listdir(test_dir):
    if f.startswith('fuzz'):
      n = int(re.match(r'fuzz-(\d+)\.js', f).group(1))
      ff = 'flags-%d.js' % n
      yield (os.path.join(test_dir, f), os.path.join(test_dir, ff))

# Some counters for the statistics.
count = 0
count_timeout = 0
count_crash = 0
count_failure = 0
failures = []

# Execute all tests in the given directory. Interpret foozzie's output and add
# it to the statistics.
for fuzz_file, flag_file in list_tests():
  cmd, output, failed, timeout = run(fuzz_file, flag_file)
  count += 1
  if timeout:
    count_timeout += 1
    continue
  if failed:
    count_failure += 1
    failures.append(failure_state(cmd, output))

with open(os.path.join(test_dir, 'failures.json'), 'w') as f:
  json.dump(failures, f)

stats = {
  'total': count,
  'timeout': count_timeout,
  'crash': count_crash,
  'failure': count_failure,
}

with open(os.path.join(test_dir, 'stats.json'), 'w') as f:
  json.dump(stats, f)
