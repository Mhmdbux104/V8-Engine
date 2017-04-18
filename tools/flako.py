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


def find_closest_build(options, revision, max_revision=None):
  print '- Finding closest build for %s' % revision
  for i in range(32):
    if revision == max_revision:
      return revision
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
    # FIXME(machenbach): Escapes closing tmp.
    raise e
  try:
    subprocess.check_output([
      SWARMING_CLIENT,
      'collect', '-S', 'https://chromium-swarm.appspot.com',
      '--json=%s' % tmp.name,
    ], stderr=subprocess.PIPE)
    # TODO(machebach): Some sanity check?
    return 0
  except subprocess.CalledProcessError as e:
    # If we fail but don't find this output, there'd be some other infra
    # error.
    return re.search(r'=== (\d+) tests failed', e.output).group(1)
  finally:
    tmp.close()
  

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
  count = 25
  while failures < 5 and attempts < 5:
    count *= 2
    failures = check_flakiness(options, isolates, count)
    attempts += 1

  assert failures >= 5, 'Not enough confidence with %d failures' % failures

  known_good = None
  known_bad = to_revision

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
    assert from_revision, 'Couldn\'t find swarming hashes.'
    isolates = get_isolates(options, from_revision)
    failures = check_flakiness(options, isolates, count)

    if failures:
      to_revision = from_revision
      continue

    # We found a good revision in the outer loop. Lets bisect.
    known_good = from_revision
    break
  else:
    assert false, 'Couldn\'t find a good revision.' 

  # TODO: Bisect between from_revision and to_revision
  print '- Starting bisection in range %s..%s' % (from_revision[:8], to_revision[:8])
  while True:
    git_range = git('log', '--format=%H', '%s..%s' % (from_revision, to_revision)).splitlines()
    if len(git_range) <= 1:
      print '- Bisect concluded range %s..%s' % (known_good[:8], known_bad[:8])
      break

    middle_revision = git_range[len(git_range)/2]
    build_revision = find_closest_build(options, middle_revision, from_revision)

    if build_revision == from_revision:
      # There are no builds in lower half. Skip it and continue.
      from_revision = middle_revision
      continue

    assert build_revision, 'Couldn\'t find swarming hashes.'

    isolates = get_isolates(options, build_revision)
    failures = check_flakiness(options, isolates, count)

    if failures:
      to_revision = build_revision
      known_bad = build_revision
    else:
      from_revision = build_revision
      known_good = build_revision


if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))
