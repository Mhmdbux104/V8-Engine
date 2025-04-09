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

from timeit import default_timer as timer

BASE_PATH = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
D8 = os.path.join(BASE_PATH, 'workdir', 'app_dir', 'd8')
TEST_CASES = os.path.join(BASE_PATH, 'workdir', 'output')

# Flags used on all fuzz jobs.
DEFAULT_FLAGS = (
  '--fuzzing --expose-gc --allow-natives-syntax --debug-code --harmony '
  '--disable-abortjs --omit-quit --disable-in-process-stack-traces '
  '--invoke-weak-callbacks --enable-slow-asserts --verify-heap'
)
DEFAULT_FLAGS = DEFAULT_FLAGS.split()

SLOW_TEST_LIMIT_SEC = 5
VERY_SLOW_TEST_LIMIT_SEC = 10

assert os.path.exists(D8)

assert(len(sys.argv) > 1)
dir_number = int(sys.argv[1])
assert(dir_number >= 0)

test_dir = os.path.join(TEST_CASES, 'dir-%d' % dir_number)
assert os.path.exists(test_dir)

ERROR_CLASSES = {
  # Reference errors:
  'SharedObject-ReferenceError':
    r':(\d+): ReferenceError: .*SharedObject is not defined',
  'Sandbox-ReferenceError':
    r':(\d+): ReferenceError: Sandbox is not defined',
  'gcparam-ReferenceError':
    r':(\d+): ReferenceError: gcparam is not defined',
  'drainMicrotasks-ReferenceError':
    r':(\d+): drainMicrotasks is not defined',
  'drainJobQueue-ReferenceError':
    r':(\d+): drainJobQueue is not defined',
  'waitForReport-ReferenceError':
    r':(\d+): ReferenceError: waitForReport is not defined',
  'test-ReferenceError':
    r':(\d+): ReferenceError: test is not defined',
  'Temporal-ReferenceError':
    r':(\d+): ReferenceError: Temporal is not defined',
  'Definition-ReferenceError':
    r':(\d+): ReferenceError: .* is not defined',
  'Access-ReferenceError':
    r':(\d+): ReferenceError: Cannot access',
  'ReferenceError':
    r':(\d+): ReferenceError:',
  # Compile errors:
  'Wasm-CompileError-Body':
    r':(\d+): CompileError: WebAssembly.Module(): Compiling function .* failed: function body must end with "end" opcode',
  'Wasm-CompileError-Index':
    r':(\d+): CompileError: WebAssembly.Module(): Compiling function .* failed: invalid local index',
  'Wasm-CompileError-Expected':
    r':(\d+): CompileError: WebAssembly.compile(): expected',
  'Wasm-CompileError-Exceeds':
    r':(\d+): CompileError: WebAssembly.Module(): Compiling function .* failed: memory index .* exceeds number of declared memories',
  'Wasm-CompileError':
    r':(\d+): CompileError: WebAssembly.Module():',
  'CompileError':
    r':(\d+): CompileError:',
  # Syntax errors:
  'Declaration-SyntaxError':
    r':(\d+): SyntaxError: Identifier .* has already been declared',
  'Super-SyntaxError':
    r':(\d+): SyntaxError: \'super\' keyword unexpected here',
  'Unary-SyntaxError':
    r':(\d+): SyntaxError: Unary operator used immediately before exponentiation expression',
  'Delete-Unqualified-SyntaxError':
    r':(\d+): SyntaxError: Delete of an unqualified identifier in strict mode',
  'Missing-Parenthesis-SyntaxError':
    r':(\d+): SyntaxError: missing \)',
  'Token-Dash-SyntaxError':
    r':(\d+): SyntaxError: Unexpected token \'-\'',
  'Token-SyntaxError':
    r':(\d+): SyntaxError: Unexpected token',
  'SyntaxError':
    r':(\d+): SyntaxError:',
  # Range errors:
  'ArrayBuffer-RangeError':
    r':(\d+): RangeError: Invalid array buffer length',
  'Callstack-RangeError':
    r':(\d+): RangeError: Maximum call stack size exceeded',
  'String-RangeError':
    r':(\d+): RangeError: Invalid string length',
  'RangeError':
    r':(\d+): RangeError:',
  # Type errors:
  'ToString-TypeError':
    r':(\d+): TypeError: Function.prototype.toString',
  'Accessor-TypeError':
    r':(\d+): TypeError: Cannot define property accessor',
  'Destructure-TypeError':
    r':(\d+): TypeError: Cannot destructure property',
  'Wasm-TypeError':
    r':(\d+): TypeError: WebAssembly.Instance():',
  'Atomics-TypeError':
    r':(\d+): TypeError: Atomics.Mutex is not a constructor',
  'Constructor-TypeError':
    r':(\d+): TypeError: .* is not a constructor',
  'Function-TypeError':
    r':(\d+): TypeError: .* is not a function',
  'Iterable-TypeError':
    r':(\d+): TypeError: function is not iterable',
  'Reflect-TypeError':
    r':(\d+): TypeError: Reflect\.set called on non-object',
  'Undefined-WScript-TypeError':
    r':(\d+): TypeError: Cannot read properties of undefined \(reading \'WScript\'\)',
  'Undefined-Exports-TypeError':
    r':(\d+): TypeError: Cannot read properties of undefined \(reading \'exports\'\)',
  'Undefined-TypeError':
    r':(\d+): TypeError: Cannot read properties of undefined',
  'TypeError':
    r':(\d+): TypeError:',
  # Misc:
  'Thrown-Object':
    r':(\d+): \[object Object\]',
  'Wasm-Body-Error':
    r':(\d+): Error: invalid body',
  'URIError':
    r':(\d+): URIError:',
  'Error':
    r':(\d+): Error:',
  'Thrown-Error':
    r':(\d+): Error',
  'Failure':
    r':(\d+): Failure:',
}

def find_source_file(input_file, line_num):
  """Find the section comment pointing to the original source file used
  for fuzzing, before a particular line number.
  """
  assert line_num
  with open(input_file) as f:
    lines = list(f.read().splitlines())[:line_num]
    for line in reversed(lines):
      match = re.search(r'// Original: (.*)', line)
      if match:
        return match.group(1)
    return None


def search_failure_state(stdout, input_file):
  """Returns a tuple (state, filename) with state being one of the
  ERROR_CLASSES above and filename being the name of the original file
  used to build the section that raised the error.
  """
  for source, regexp in ERROR_CLASSES.items():
    match = re.search(regexp, stdout)
    if not match:
      continue
    if match.groups() and int(match.group(1)):
      # We have a line number
      return source, find_source_file(input_file, int(match.group(1)))
    else:
      # No line number
      return source, None
  return 'Other', None

def failure_state(command, stdout):
  """Returns a dict with a state key that can be used to dedupe similar
  cases. The remaining entries are metadata to support a manual analysis.
  """
  input_file = command.split()[-1]
  state, source = search_failure_state(stdout, input_file)
  return dict(
      {'state': state, 'source': source},
      command=command,
      input=input_file,
      output=stdout,
  )

def random_seed():
  """Returns random, non-zero seed."""
  seed = 0
  while not seed:
    seed = random.SystemRandom().randint(-2147483648, 2147483647)
  return seed

def decode(output):
  try:
    return output.decode('utf-8')
  except UnicodeDecodeError:
    return output.decode('latin-1')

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
    return (cmd, decode(output), 0, 0)
  except subprocess.TimeoutExpired as e:
    if random.random() < 0.05:
      print(cmd)
    return (cmd, '', 0, 1)
  except Exception as e:
    return (cmd, decode(e.output), 1, 0)


def timed_run(fuzz_file, flag_file):
  start = timer()
  result = run(fuzz_file, flag_file)
  duration = timer() - start

  slow = VERY_SLOW_TEST_LIMIT_SEC >= duration > SLOW_TEST_LIMIT_SEC
  very_slow = duration > VERY_SLOW_TEST_LIMIT_SEC

  return result + (very_slow, slow,)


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
count_very_slow = 0
count_slow = 0
count_crash = 0
count_failure = 0
failures = []

# Execute all tests in the given directory. Interpret foozzie's output and add
# it to the statistics.
for fuzz_file, flag_file in list_tests():
  cmd, output, failed, timeout, very_slow, slow = timed_run(fuzz_file, flag_file)
  count += 1
  if timeout:
    count_timeout += 1
    continue
  if very_slow:
    count_very_slow += 1
  if slow:
    count_slow += 1
  if failed:
    count_failure += 1
    failures.append(failure_state(cmd, output))

with open(os.path.join(test_dir, 'failures.json'), 'w') as f:
  json.dump(failures, f)

stats = {
  'total': count,
  'slow': count_slow,
  'very_slow': count_very_slow,
  'timeout': count_timeout,
  'crash': count_crash,
  'failure': count_failure,
}

with open(os.path.join(test_dir, 'stats.json'), 'w') as f:
  json.dump(stats, f)
