#!/usr/bin/env python
# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import json
import os
import subprocess
import sys
import tempfile

BASE_PATH = os.path.abspath(os.path.dirname(os.path.dirname(__file__)))
SWARMING_CLIENT = os.path.join(
    BASE_PATH, 'tools', 'swarming_client', 'swarming.py')

def git(*args):
  return subprocess.check_output(
      ('git',) + args, 
      cwd=BASE_PATH,
  ).strip()

def check_flakiness(options, revision, count):
  tmp = tempfile.NamedTemporaryFile(delete=True)
  subprocess.check_output([
    'gsutil.py', '--', 'cp',
    '%s%s.json' % (options.gs_prefix, revision),
    tmp.name,
  ])
  isolates = json.load(tmp)
  tmp.close()
  print isolates

def main(args):
  parser = argparse.ArgumentParser(description='')
  parser.add_argument('--gs-prefix',
                      help='')
  parser.add_argument('--to-revision', default='HEAD',
                      help='')
  options = parser.parse_args(args)
  to_revision = git('rev-parse', options.to_revision)

  # First get confidence that this is flaky in to_revision.
  
  initialized = False
  from_revision = to_revision
  count = 0
  while count < 3:
    count += 1
    last_from_revision = from_revision
    from_revision = git('rev-parse', '%s~2' % to_revision)
    to_revision = last_from_revision

    git_range = git('log', '--format=%H', '%s^..%s' % (from_revision, to_revision)).splitlines()

    builds = []
    for commit in git_range:
      try:
        subprocess.check_output(
            ['gsutil.py', '--', 'ls', '%s%s.json' %
             (options.gs_prefix, commit)],
            stderr=subprocess.PIPE,
        )
        builds.append(commit)
      except subprocess.CalledProcessError:
        pass
    if not builds:
      continue

    if not initialized:
      initialized = True
      failures = check_flakiness(options, builds[0], count=100)
      if not failures:
        print 'Initial build %s doesn\'t seem to be flaky.' % builds[0]
        break
    print git_range

if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))
