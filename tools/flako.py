#!/usr/bin/env python
# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import json
import os
import re
import subprocess
import sys
import tempfile

BASE_PATH = os.path.abspath(os.path.dirname(os.path.dirname(__file__)))
SWARMING_CLIENT = os.path.join(
    BASE_PATH, 'tools', 'swarming_client', 'swarming.py')


SWARMING_TRIGGER = "trigger --swarming https://chromium-swarm.appspot.com --isolate-server https://isolateserver.appspot.com --priority 35 --expiration 3600 --io-timeout 300 --hard-timeout 2700 --dimension cpu x86-64 --dimension gpu none --dimension os Ubuntu-14.04 --dimension pool Chrome --tag purpose:flako %s"

SWARMING_EXTRA_ARGS = "-- --progress=verbose --mode Debug --arch x64 --outdir out --buildbot --timeout=200 --random-seed=2140216864 mjsunit/es6/unscopables --no-harness --swarming --variants=noturbofan_stress --random-seed-stress-count=%d"


def git(*args):
  return subprocess.check_output(
      ('git',) + args, 
      cwd=BASE_PATH,
  ).strip()


def has_build(options, revision):
  try:
    subprocess.check_output(
        ['gsutil.py', '--', 'ls', '%s%s.json' %
         (options.gs_prefix, revision)],
        stderr=subprocess.PIPE,
    )
    return True
  except subprocess.CalledProcessError:
    return False


def find_closest_build(options, revision):
  print '- Finding closest build for %s' % revision
  for i in range(16):
    if has_build(options, revision):
      print '-- Found %s' % revision
      return revision
    revision = git('rev-parse', '%s^' % revision)
  return None


def get_isolates(options, revision):
  tmp = tempfile.NamedTemporaryFile(delete=True)
  # HACK: Writing to open file works on linux only.
  subprocess.check_output([
    'gsutil.py', '--', 'cp',
    '%s%s.json' % (options.gs_prefix, revision),
    tmp.name,
  ], stderr=subprocess.PIPE)
  isolates = json.load(tmp)
  tmp.close()
  return isolates


def check_flakiness(options, isolates, count):
  print '-- Checking flakiness with %d runs' % count
  tmp = tempfile.NamedTemporaryFile(delete=True)
  # HACK: Writing to open file works on linux only.
  tr = SWARMING_TRIGGER % isolates['mjsunit']
  extra = SWARMING_EXTRA_ARGS % count
  args = [SWARMING_CLIENT] + tr.split(' ')
  args.append('--dump-json=%s' % tmp.name)
  args += extra.split(' ')
  try:
    output = subprocess.check_output(args, stderr=subprocess.STDOUT)
    match = re.search(r'(https://chromium-swarm.appspot.com/user/task/\w+)', output)
    if match:
      print '-- %s' % match.group(1)
  except subprocess.CalledProcessError as e:
    print e.output
    raise e
  try:
    subprocess.check_output([
      SWARMING_CLIENT,
      'collect', '-S', 'https://chromium-swarm.appspot.com',
      '--json=%s' % tmp.name,
    ], stderr=subprocess.PIPE)
  except subprocess.CalledProcessError as e:
    # If we fail but don't find this output, there'd be some other infra
    # error.
    tmp.close()
    return re.search(r'=== (\d+) tests failed', e.output).group(1)
  tmp.close()
  # TODO(machebach): Some sanity check?
  return 0


def main(args):
  parser = argparse.ArgumentParser(description='')
  parser.add_argument('--gs-prefix',
                      help='')
  parser.add_argument('--to-revision', default='HEAD',
                      help='')
  options = parser.parse_args(args)
  to_revision = git('rev-parse', options.to_revision)

  # First get confidence that this is flaky in to_revision.
  to_revision = find_closest_build(options, to_revision)
  assert to_revision, 'Couldn\'t find swarming hashes.'
  isolates = get_isolates(options, to_revision)
  failures = 0
  attempts = 0
  count = 50
  while failures < 5 and attempts < 5:
    count *= 2
    failures = check_flakiness(options, isolates, count)
    attempts += 1

  assert failures >= 5, 'Not enough confidence with %d failures' % failures

  # TODO: Maybe track known good, known bad

  from_revision = to_revision
  attempts = 0
  window = 2
  while attempts < 3:
    attempts += 1
    last_from_revision = from_revision
    from_revision = git('rev-parse', '%s~%d' % (to_revision, window))
    window *= 2

    # Check if from_revision is bad already.
    from_revision = find_closest_build(options, from_revision)
    isolates = get_isolates(options, from_revision)
    failures = check_flakiness(options, isolates, count)

    if failures:
      to_revision = from_revision
      continue

    # We found a good revision in the outer loop. Lets bisect.
    # TODO: Bisect between from_revision and to_revision
    assert False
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

    print git_range

if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))
