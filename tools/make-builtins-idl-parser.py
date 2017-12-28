#!/usr/bin/env python
# Copyright 2014 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""This program either generates the parser files for the csa idl-based 
builtins and updates the cannonical lexer/parser files or copies the
cannonical checked-in files to the generated location if antlr isn't
available."""

import subprocess
import sys
import os
import ntpath
from shutil import copyfile

def copy_idl_parser_files(srcdir, destdir):
  files = os.listdir(srcdir)
  for f in files:
    if (f.startswith('CodeStubAssembler') and
        (f.endswith(".cpp") or f.endswith(".h"))):      
      src = os.path.join(srcdir, f)
      dest = os.path.join(destdir, f)
      copyfile(src, dest)

if os.path.isfile(sys.argv[2]):
  basename = ntpath.basename(sys.argv[2])
  dest = os.path.join(sys.argv[1], basename)
  copyfile(sys.argv[2], dest)
  cwd = os.getcwd()
  os.chdir(sys.argv[1])
  cargs = ['antlr4', '-visitor', basename]
  result = subprocess.call(cargs)
  os.chdir(cwd)  
  if result == 0:
    copy_idl_parser_files(sys.argv[1], ntpath.dirname(sys.argv[2]));
  sys.exit(result)
else:
  copy_idl_parser_files(sys.argv[2], sys.argv[1]);
