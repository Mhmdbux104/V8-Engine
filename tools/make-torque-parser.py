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

basename = ntpath.basename(sys.argv[1])
dirname = ntpath.dirname(sys.argv[1]);
cwd = os.getcwd()
os.chdir(dirname)
cargs = ['java', '-Xmx500M', 'org.antlr.v4.Tool', '-visitor', basename]
result = subprocess.call(cargs)
os.chdir(cwd)
if result == 0:
  result = copyfile(sys.argv[1], sys.argv[2]);
exit(result);
