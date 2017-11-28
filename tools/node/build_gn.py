#!/usr/bin/env python
# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""
Use this script to fetch all dependencies for V8

Usage: build_node.py <Debug/Release> <v8-path> <build_path>
"""

import os
import subprocess
import sys

import node_common

GN_ARGS = """
  v8_monolithic = true
  is_component_build = false
  v8_use_external_startup_data = false
  use_custom_libcxx = false
  use_sysroot = false
"""

def Build(v8_path, build_path, depot_tools, build_mode):
  print "Setting GN args."
  args_file = open(os.path.join(build_path, "args.gn"), "w")
  args_file.write(GN_ARGS)
  args_file.write("is_debug = %s" % ("true" if is_debug else "false"))
  args_file.close()
  gn = os.path.join(depot_tools, "gn")
  subprocess.check_call([gn, "gen", "-C", build_path], cwd=v8_path)
  ninja = os.path.join(depot_tools, "ninja")
  print "Building."
  subprocess.check_call([ninja, "-v", -C", build_path, "v8_monolith"],
                        cwd=v8_path)

def Main(v8_path, build_path, is_debug):
  # Verify paths.
  v8_path = os.path.abspath(v8_path)
  assert os.path.isdir(v8_path)
  build_path = os.path.abspath(build_path)
  if not os.path.isdir(build_path):
    os.makedirs(build_path)

  # Check out depot_tools if necessary.
  depot_tools = node_common.EnsureDepotTools(v8_path, False)
  assert depot_tools is not None

  # Build with GN.
  Build(v8_path, build_path, depot_tools, build_mode)

if __name__ == "__main__":
  build_mode = sys.argv[1]
  v8_path = sys.argv[2]
  build_path = sys.argv[3]
  assert build_mode == "Debug" or build_mode == "Release"
  is_debug = build_mode == "Debug"
  Main(v8_path, build_path, is_debug)
