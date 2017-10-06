#!/usr/bin/python
# Copyright 2017 The Chromium Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import glob
import logging
import os
import psutil
import shutil
import sys


ROOT_DIR = '/b'


def setup_logging(args):
  logging.basicConfig(
      level=logging.DEBUG if args.verbose else logging.INFO,
      stream=sys.stdout, format='%(asctime)-15s %(message)s')


def parse_args(argv):
  parser = argparse.ArgumentParser(
      'Stops all discovered swarming bots in the root directory')
  parser.add_argument(
      '-r', '--root-dir', default=ROOT_DIR,
      help='Path to the root directory in which bot directories are to be '
           'created. Defaults to /b')
  parser.add_argument(
      '-v', '--verbose', action='store_true',
      help='Print debug-level log lines')
  parser.add_argument(
      '-c', '--cleanup', action='store_true',
      help='Also removes any swarming bot directories (even if not running)')
  return parser.parse_args(argv)


def is_swarming_bot_proc(p, lck_files):
  try:
    if hasattr(p, 'get_open_files'):
      open_files = [os.path.abspath(f.path) for f in p.get_open_files()]
    else:
      open_files = [os.path.abspath(f.path) for f in p.open_files()]
    return any(os.path.abspath(lck_file) in open_files for lck_file in lck_files)
  except psutil.AccessDenied:
    return False


def main(argv):
  args = parse_args(argv)
  setup_logging(args)

  lck_files = glob.glob('%s/s*/swarming.lck' % args.root_dir)
  swarming_bot_procs = [
    p for p in psutil.process_iter() if is_swarming_bot_proc(p, lck_files)]
  map(lambda p: p.terminate(), swarming_bot_procs)
  logging.debug('Waiting for %d processes to stop', len(swarming_bot_procs))
  map(lambda p: p.wait(), swarming_bot_procs)
  logging.info('Stopped %d processes', len(swarming_bot_procs))

  if args.cleanup:
    bot_files = glob.glob('%s/s*/swarming_bot.zip' % args.root_dir)
    logging.debug('Discovered the following bot files: %s', bot_files)
    bot_dirs = map(os.path.dirname, bot_files)
    map(shutil.rmtree, bot_dirs)
    logging.info('Removed %d bot directories', len(bot_files))


if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))
