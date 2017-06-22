#!/usr/bin/env python
# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""
Enumerates relevant build files for each platform.

This can be used to filter the build directory before making an official
archive. The archive should only contain files required for running or
static linking, e.g. executables, startup files, libraries.

The script is limited to release builds and assumes GN.
"""

import argparse
import glob
import itertools
import json
import os
import re
import sys

EXECUTABLES = [
  'd8',
  'v8_hello_world',
  'v8_parser_shell',
  'v8_sample_process',
  'v8_shell',
]

SUPPLEMENTARY_FILES = [
  'icudtl.dat',
  'natives_blob.bin',
  'snapshot_blob.bin',
  'v8_build_config.json',
]

LIBS = {
  'linux': ['*.a', '*.so'],
  'mac': ['*.a', '*.so'],
  'win': ['*.lib', '*.dll'],
}


def main(argv):
  parser = argparse.ArgumentParser(description=__doc__)

  parser.add_argument('-d', '--dir', required=True,
                      help='Absolute path to the build directory.')
  parser.add_argument('-p', '--platform', required=True,
                      help='Target platform name: win|mac|linux.')
  parser.add_argument('-o', '--output', required=True,
                      help='Absolute path to an output file. The files will '
                           'be stored in json format as a list with absolute '
                           'paths.')
  args = parser.parse_args()

  if not os.path.exists(args.dir) or not os.path.isdir(args.dir):
    raise Exception('%s is not an existing directory.' % args.dir)

  abs_path = lambda f: os.path.join(args.dir, f)
  abs_path_obj = lambda f: os.path.join(args.dir, 'obj', f)
  abs_path_exe = lambda f: os.path.join(
      args.dir, f + ('.exe' if args.platform == 'win' else ''))
  iter_libraries = lambda path_join_fun: itertools.chain(
      *map(glob.iglob, map(path_join_fun, LIBS[args.platform])))

  list_of_files = []

  # Add toplevel executables.
  list_of_files.extend(
      abs_path_exe(f)
      for f in EXECUTABLES
      if os.path.exists(abs_path_exe(f))
  )

  # Add toplevel supplementary files.
  list_of_files.extend(
      abs_path(f)
      for f in SUPPLEMENTARY_FILES
      if os.path.exists(abs_path(f))
  )

  # Add toplevel libraries.
  list_of_files.extend(iter_libraries(abs_path))

  # Add libraries from obj directory.
  list_of_files.extend(iter_libraries(abs_path_obj))

  with open(args.output, 'w') as f:
    json.dump(list_of_files, f)

  return 0


if __name__ == '__main__':
  sys.exit(main(sys.argv))
