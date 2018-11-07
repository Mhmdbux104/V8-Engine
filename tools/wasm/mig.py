#!/usr/bin/env python
# coding: utf-8

# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.


import argparse
import os
import subprocess
import sys

def main(args):
  parser = argparse.ArgumentParser()
  parser.add_argument('--sdk', help='Path to SDK')
  parser.add_argument('defs')
  parser.add_argument('user_c')
  parser.add_argument('server_c')
  parser.add_argument('user_h')
  parser.add_argument('server_h')
  parsed = parser.parse_args(args)

  command = ['mig',
             '-user', parsed.user_c,
             '-server', parsed.server_c,
             '-header', parsed.user_h,
             '-sheader', parsed.server_h,
            ]
  if parsed.sdk is not None:
    command.extend(['-isysroot', parsed.sdk])
  command.append(parsed.defs)
  subprocess.check_call(command)

  file = open(parsed.server_h, 'r+')
  contents = file.read()
  contents = '''\
#ifdef __cplusplus
extern "C" {
#endif

''' + contents + '''\

#ifdef __cplusplus
}
#endif
'''
  file.seek(0)
  file.truncate()
  file.write(contents)
  file.close()

if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))
