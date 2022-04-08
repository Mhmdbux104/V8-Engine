#!/usr/bin/env python3
# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from asyncio import subprocess
from optparse import (AmbiguousOptionError, BadOptionError, OptionParser)
from pathlib import Path
import shlex
import tempfile
import os
import subprocess

from unittest import result


class PassThroughOptionParser(OptionParser):

  def _process_args(self, largs, rargs, values):
    while rargs:
      try:
        OptionParser._process_args(self, largs, rargs, values)
      except (BadOptionError, AmbiguousOptionError) as e:
        largs.append(e.opt_str)


renderer_cmd_file = Path(__file__).parent / 'linux-perf-renderer-cmd.sh'
assert renderer_cmd_file.is_file()
renderer_cmd_prefix = f"{renderer_cmd_file} --perf-data-prefix=chrome_renderer"

# ==============================================================================

usage = """Usage: %prog $CHROME_BIN [options] [$URL]
"""
parser = PassThroughOptionParser(usage=usage)
parser.add_option("--js-flags", dest="js_flags")
parser.add_option("--user-data-dir", dest="user_data_dir", default=None)
parser.add_option(
    '--perf-data-dir',
    default=None,
    help="Output directory for linux perf profile files")
parser.add_option(
    "--profile-browser-process",
    action="store_true",
    default=False,
    help="Also start linux-perf for the browser process. "
    "Outputs 'browser_*.perf.data' in the CDW")
parser.add_option(
    "--renderer-cmd-prefix",
    default=None,
    help=f"Default: {renderer_cmd_prefix}")

# ==============================================================================

(options, args) = parser.parse_args()

if len(args) == 0:
  parser.error("No chrome binary provided")

chrome_bin = Path(args.pop(0))
if not chrome_bin.exists():
  parser.error(f"Chrome '{chrome_bin}' does not exist")

if options.renderer_cmd_prefix is not None:
  if options.perf_data_dir is not None:
    parser.error("Cannot specify --perf-data-dir "
                 "if a custom --renderer-cmd-prefix is provided")
else:
  options.renderer_cmd_prefix = str(renderer_cmd_file)

if options.perf_data_dir is None:
  options.perf_data_dir = Path.cwd()
else:
  options.perf_data_dir = Path(options.perf_data_dir).absolute()

if not options.perf_data_dir.is_dir():
  parser.error(f"--perf-data-dir={options.perf_data_dir} "
               "is not an directory or does not exist.")

# ==============================================================================
old_cwd = Path.cwd()
os.chdir(options.perf_data_dir)

# ==============================================================================
with tempfile.TemporaryDirectory(prefix="chrome-") as tmp_dir_path:
  tempdir = Path(tmp_dir_path)
  cmd = [str(chrome_bin), f"--js-flags={options.js_flags}"]
  if options.user_data_dir is None:
    cmd.append(f"--user-data-dir={tempdir}")
  cmd += [
      "--no-sandbox",
      "--incognito",
      # "--enable-benchmarking",
      f"--renderer-cmd-prefix={options.renderer_cmd_prefix}",
      "--js-flags="
      "--perf-prof --no-write-protect-code-memory "
      f"--interpreted-frames-native-stack {options.js_flags}"
  ]

  if options.profile_browser_process:
    perf_data_file = f"browser_{tempdir.name}.perf.data"
    perf_cmd = [
        "perf", "record", "--call-graph=fp", "--freq=max", "--clockid=mono",
        f"--output={perf_data_file}", "--"
    ]
    cmd = perf_cmd + cmd

  cmd += args

  print("Chrome CMD: ", shlex.join(cmd))
  subprocess.run(cmd)


# ==============================================================================
def inject_v8_symbols(perf_dat_file):
  output_file = perf_dat_file.with_suffix(".data.jitted")
  cmd = [
      "perf", "inject", "--jit", f"--input={perf_dat_file}",
      f"--output={output_file}"
  ]
  try:
    subprocess.run(cmd)
  except:
    print(shlex.join(cmd))
    raise
  return output_file


results = []
for perf_data in options.perf_data_dir.glob("*perf.data"):
  try:
    output_file = inject_v8_symbols(perf_data).relative_to(old_cwd)
    print(f"Processed: {perf_data.relative_to(old_cwd)} => {output_file}")
    results.append(output_file)
  except:
    pass

print(f"ALL: pprof -flame { ' '.join(map(str,results))}")
