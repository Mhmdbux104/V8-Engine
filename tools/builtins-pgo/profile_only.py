#!/usr/bin/env python3

# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.

import subprocess
import argparse
from pathlib import Path

parser = argparse.ArgumentParser(
    description='Generate builtin PGO profiles. ' +
    'The script has is designed to run in swarming context where the isolate aready contains the instrumented binary.'
)
parser.add_argument(
    '--v8-target-cpu',
    help='target cpu to build the profile for: x64 or arm64')
parser.add_argument(
    '--benchmark_path',
    default=Path('./JetStream2/cli.js'),
    help='path to benchmark runner .js file, usually JetStream2\'s `cli.js`',
    type=Path)
parser.add_argument(
    '--d8-path',
    default=Path('./out/build/d8'),
    help='path to the d8 executable, by default `./out/build/d8` in swarming context. Use together with `--profile-only`',
    type=Path)
parser.add_argument(
    '--profile-out-dir',
    default=Path('.'),
    help='path where the profile file will be generated.',
    type=Path)


args = parser.parse_args()

def run(cmd, **kwargs):
  print(f"# CMD: {cmd} {kwargs}")
  return subprocess.run(cmd, **kwargs, check=True)

tools_pgo_dir = Path(__file__).parent
root_dir = tools_pgo_dir.parent.parent

benchmark_dir = (root_dir / args.benchmark_path).parent.absolute()
benchmark_file = args.benchmark_path.name
log_path = (tools_pgo_dir / "v8.builtins.pgo").absolute()
d8_path = (root_dir / args.d8_path).absolute()
cmd = f'{d8_path} --turbo-profiling-output={log_path} {benchmark_file}'.split()
run(cmd, cwd=str(benchmark_dir))

get_hints_path = (tools_pgo_dir / "get_hints.py").absolute()
profile_path = (root_dir / args.profile_out_dir / f"{args.v8_target_cpu}.profile").absolute()
run(f'{get_hints_path} {log_path} {profile_path}'.split())

