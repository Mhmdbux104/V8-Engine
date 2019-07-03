#!/usr/bin/env python3
# Copyright 2019 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
import argparse
import csv
import itertools
import os
import subprocess
import sys

parser = argparse.ArgumentParser()
parser.add_argument("--name", required=True, help="name of the builtin (e.g. LdaNamedProperty)")
parser.add_argument("--source", required=True, help="assembly source of the builtin")
parser.add_argument("--output", default="logs.tsv", help="file to otuput to")
parser.add_argument("--target", required=True, help="unstripped lib path")
parser.add_argument("--ltp", default="./tools/linux-tick-processor", help="path to the linux-tick-processor", metavar="PATH")
parser.add_argument("--d8path", required=True, help="path to the v8 output folder", metavar="PATH")
parser.add_argument("log", nargs="+", help="tick processor log files")
parser.add_argument("--show-stderr", action="store_true", help="do not hide stderrr")
args = parser.parse_args()

def process(log_file):
  print(f"Processing {log_file}")
  cmd = [
    args.ltp,
    f"--target={args.target}/",
    f"--annotate-builtin={args.name}",
    f"--annotate-builtin-source={args.source}",
    log_file,
  ]
  env = {
    "D8_PATH": args.d8path,
  }
  output = subprocess.run(
    cmd,
    check=True,
    stdout=subprocess.PIPE,
    stderr=sys.stderr if args.show_stderr else subprocess.DEVNULL,
    env={**os.environ, **env}
  )
  return ("" if int(tick) < 0 else tick for tick in output.stdout.decode().splitlines())

with open(args.source) as source, open(args.output, "w", newline="") as output:
  results = itertools.zip_longest(*(process(log) for log in args.log))
  writer = csv.writer(output, dialect='excel-tab')
  writer.writerow(args.log)
  for ticks, line in zip(results, source):
    writer.writerow(ticks + (line.strip(),))
print(f"Wrote to {args.output}")
