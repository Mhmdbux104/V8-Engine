# Copyright 2017 The Chromium Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import glob
import logging
import os
import sys
import subprocess


ROOT_DIR = '/b'


def start_bot_in_background(bot_file):
  cmd = [sys.executable, bot_file, 'start_bot']
  bot_dir = os.path.dirname(bot_file)
  devnull = open(os.devnull, 'w')
  p = subprocess.Popen(
      cmd, stdout=devnull, stderr=subprocess.STDOUT, cwd=bot_dir)
  logging.info('Started %s in %s with pid %d', cmd, bot_dir, p.pid)
  return p


def setup_logging(args):
  logging.basicConfig(
      level=logging.DEBUG if args.verbose else logging.WARN,
      stream=sys.stdout, format='%(asctime)-15s %(message)s')


def parse_args(argv):
  parser = argparse.ArgumentParser(
      'Discovers directories with swarming bots and starts all of them.')
  parser.add_argument(
      '-r', '--root-dir', default=ROOT_DIR,
      help='Path to the root directory in which to search for bot directories. '
           'Defaults to /b.')
  parser.add_argument(
      '-w', '--wait', action='store_true',
      help='Wait until all started bots have been terminated.')
  parser.add_argument(
      '-v', '--verbose', action='store_true',
      help='Print debug-level log lines.')
  return parser.parse_args(argv)


def main(argv):
  args = parse_args(argv)
  setup_logging(args)
  bot_files = glob.glob('%s/s*/swarming_bot.zip' % args.root_dir)
  logging.debug('Discovered the following bot files: %s', bot_files)
  procs = map(start_bot_in_background, bot_files)
  if args.wait:
    logging.info('Waiting for %d started processes to terminate', len(procs))
    for p in procs:
      p.wait()


if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))
