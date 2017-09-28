# Copyright 2017 The Chromium Authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import logging
import os
import requests
import shutil
import sys


SWARMING_SERVER_URL = 'https://chromium-swarm.appspot.com/'
NUM_BOTS = 10
ROOT_DIR = '/b'


def setup_logging(args):
  logging.basicConfig(
      level=logging.DEBUG if args.verbose else logging.WARN,
      stream=sys.stdout, format='%(asctime)-15s %(message)s')


def prepare_dir(args, bot_dir):
  if os.path.exists(bot_dir):
    if args.cleanup:
      logging.info('Removing existing directory %s', bot_dir)
      shutil.rmtree(bot_dir)
    else:
      raise Exception('Directory %s already exists' % bot_dir)

  logging.info('Creating directory %s', bot_dir)
  os.makedirs(bot_dir)


def download_swarming_zip(args, bot_dir):
  # 'stream=True' was known to have issues with GAE. Bot code is not large, it's
  # fine to download it in memory.
  logging.info('Downloading swarming_bot.zip to %s', bot_dir)
  r = requests.get('%s/bot_code' % args.swarming_server_url, stream=False)
  r.raise_for_status()
  zip_file = os.path.join(bot_dir, 'swarming_bot.zip')
  with open(zip_file, 'wb') as f:
    f.write(r.content)


def parse_args(argv):
  parser = argparse.ArgumentParser(
      'Bootstraps multiple swarming bots by creating directories and '
      'downloading swarming_bot.zip into each of them')
  parser.add_argument(
      '-r', '--root-dir', default=ROOT_DIR,
      help='Path to the root directory in which bot directories are to be '
           'created. Defaults to /b')
  parser.add_argument(
      '-n', '--num-bots', default=NUM_BOTS, type=int,
      help='Number of bots to bootstrap')
  parser.add_argument(
      '-c', '--cleanup', action='store_true', default=False,
      help='Remove existing directories before bootstrapping')
  parser.add_argument(
      '-s', '--swarming-server-url', default=SWARMING_SERVER_URL,
      help='URL to the swarming server from which to download swarming_bot.zip')
  parser.add_argument(
      '-v', '--verbose', action='store_true',
      help='Print debug-level log lines')
  return parser.parse_args(argv)



def main(argv):
  args = parse_args(argv)
  setup_logging(args)
  for i in range(args.num_bots):
    bot_dir = os.path.join(args.root_dir, 's%d' % i)
    prepare_dir(args, bot_dir)
    try:
      download_swarming_zip(args, bot_dir)
    except:
      logging.debug('Removing directory %s after an error', bot_dir)
      shutil.rmtree(bot_dir, ignore_errors=True)  # cleanup if something failed
      raise


if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))
