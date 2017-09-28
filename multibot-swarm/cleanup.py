# Copyright 2017 The Chromium Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import glob
import logging
import os
import shutil
import sys


ROOT_DIR = '/b'


def setup_logging(args):
  logging.basicConfig(
      level=logging.DEBUG if args.verbose else logging.INFO,
      stream=sys.stdout, format='%(asctime)-15s %(message)s')


def parse_args(argv):
  parser = argparse.ArgumentParser(
      'Removes all discovered swarming bots from the root directory.')
  parser.add_argument(
      '-r', '--root-dir', default=ROOT_DIR,
      help='Path to the root directory in which bot directories are to be '
           'created. Defaults to /b.')
  parser.add_argument(
      '-v', '--verbose', action='store_true',
      help='Print debug-level log lines.')
  return parser.parse_args(argv)



def main(argv):
  args = parse_args(argv)
  setup_logging(args)
  bot_files = glob.glob('%s/s*/swarming_bot.zip' % args.root_dir)
  logging.debug('Discovered the following bot files: %s', bot_files)
  bot_dirs = map(os.path.dirname, bot_files)
  map(shutil.rmtree, bot_dirs)
  logging.info('Removed %d bot directories', len(bot_files))


if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))

