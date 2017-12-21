#!/usr/bin/env python
# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import contextlib
import json
import os
import shutil
import re
import subprocess
import sys
import tempfile

BASE_PATH = os.path.abspath(os.path.dirname(os.path.dirname(__file__)))
SWARMING_CLIENT = os.path.join(
    BASE_PATH, 'tools', 'swarming_client', 'swarming.py')

#SWARMING_TRIGGER = "trigger --swarming https://chromium-swarm.appspot.com --isolate-server https://isolateserver.appspot.com --raw-cmd --priority 35 --expiration 3600 --io-timeout 600 --hard-timeout 4000 --dimension cpu x86-64 --dimension gpu none --dimension os Windows-7-SP1 --dimension pool Chrome --tag purpose:flako --isolated %s"

SWARMING_TRIGGER = "trigger --swarming https://chromium-swarm.appspot.com --isolate-server https://isolateserver.appspot.com --raw-cmd --priority 35 --expiration 7200 --io-timeout 600 --hard-timeout 7200 --dimension cpu x86-64 --dimension gpu none --dimension os Ubuntu-14.04 --dimension pool Chrome --tag purpose:flako --isolated %s"

#SWARMING_TRIGGER = "trigger --swarming https://chromium-swarm.appspot.com --isolate-server https://isolateserver.appspot.com --raw-cmd --priority 35 --expiration 7200 --io-timeout 600 --hard-timeout 7200 --dimension cpu x86-64 --dimension gpu none --dimension os Mac-10.9 --dimension pool Chrome --tag purpose:flako --isolated %s"

#SWARMING_EXTRA_ARGS = "-- --progress=verbose --mode Debug --arch x64 --outdir out --buildbot --timeout=200 --random-seed=2140216864 mjsunit/es6/unscopables --no-harness --swarming --variants=noturbofan_stress --random-seed-stress-count=%d"

SWARMING_EXTRA_ARGS = "-- tools/run-tests.py --progress=verbose --mode Release --outdir out --buildbot --timeout=10 cctest/test-global-handles/PhatomHandlesWithoutCallbacks --swarming --variants=stress_incremental_marking --random-seed-stress-count=%d"

#SWARMING_EXTRA_ARGS = "-- --progress=verbose --mode Release_x64 --arch x64 --outdir out --buildbot --timeout=200 mjsunit/regress/regress-667603 --swarming --variants=wasm_traps --random-seed-stress-count=%d"

#SWARMING_EXTRA_ARGS = "-- --progress=verbose --mode Release --arch ia32 --outdir out --buildbot --timeout=200 mjsunit/compiler/deopt-materialize-accumulator --swarming --variants=noturbofan_stress --isolates --random-seed-stress-count=%d"

#SWARMING_TRIGGER = "trigger --swarming https://chromium-swarm.appspot.com --isolate-server https://isolateserver.appspot.com --priority 35 --expiration 3600 --io-timeout 300 --hard-timeout 2700 --dimension cpu x86-64 --dimension gpu none --dimension os Ubuntu-14.04 --dimension pool Chrome --tag purpose:flako %s"

#SWARMING_EXTRA_ARGS = "-- --progress=verbose --mode Release --arch ia32 --outdir out --buildbot --timeout=200 test262/built-ins/Atomics/wait/did-timeout --swarming --variants=fullcode --random-seed=546444350 --random-seed-stress-count=%d"


@contextlib.contextmanager
def temp_dir():
  """Wrapper making a temporary directory available."""
  path = None
  try:
    path = tempfile.mkdtemp('v8_test_')
    yield path
  finally:
    if path:
      shutil.rmtree(path)


def git(*args):
  return subprocess.check_output(
      ('git',) + args, 
      cwd=BASE_PATH,
  ).strip()


def has_build(options, revision):
  try:
    # TODO(machenbach): Make oauth login more robust. Requires to be logged in.
    # Use this on certificate error:
    # gcloud config set pass_credentials_to_gsutil false
    subprocess.check_output(
        ['gsutil.py', '--', 'ls', '%s%s.json' %
         (options.gs_prefix, revision)],
        stderr=subprocess.PIPE,
    )
    return True
  except subprocess.CalledProcessError as e:
    # print e
    return False


def find_closest_build(options, revision, max_revision=None):
  print '- Searching build for %s' % revision
  for i in range(32):
    if revision == max_revision:
      return revision
    if has_build(options, revision):
      print '-- Found %s' % revision
      return revision
    revision = git('rev-parse', '%s^' % revision)
  return None


def check_flakiness(options, isolates, count):
  print '-- Checking flakiness with %d runs' % count
  tmp = tempfile.NamedTemporaryFile(delete=True)
  # HACK: Writing to open file works on linux only.
  # FIXME(machenbach): Hardcoded test suite.
  tr = SWARMING_TRIGGER % isolates['bot_default']
  #tr = SWARMING_TRIGGER % isolates['benchmarks']
  #tr = SWARMING_TRIGGER % isolates['mjsunit']
  #tr = SWARMING_TRIGGER % isolates['test262']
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
    try:
      return int(re.search(r'=== (\d+) tests failed', e.output).group(1))
    except Exception:
      return 111
  finally:
    tmp.close()


class Runner(object):
  def __init__(self, options):
    self._options = options
    self._isolates = {}
    self.count = 1000

  def _get_isolates(self, revision):
    if revision in self._isolates:
      return self._isolates[revision]

    with temp_dir() as path:
      file_name = '%s.json' % revision
      destination = os.path.join(path, file_name)
      subprocess.check_output([
        'gsutil.py', '--', 'cp',
        self._options.gs_prefix + file_name,
        destination,
      ], stderr=subprocess.PIPE)
      with open(destination) as f:
        self._isolates[revision] = json.load(f)
      return self._isolates[revision]

  def calibrate(self, revision):
    failures = 0
    attempts = 0
    while failures < 4 and attempts < 5:
      # TODO(machenbach): Calculate better count based on test duration.
      self.count *= 2
      failures = self.check(revision)
      attempts += 1
    return failures >= 4

  def check(self, revision):
    isolates = self._get_isolates(revision)
    failures = check_flakiness(self._options, isolates, self.count)
    print '-- Found %d failures' % failures
    return failures


def bisect_back(options, runner, to_revision):
  from_revision = to_revision
  attempts = 0
  window = 1
  while attempts < 10:
    attempts += 1
    last_from_revision = from_revision
    from_revision = git('rev-parse', '%s~%d' % (to_revision, window))
    window *= 2

    # Check if from_revision is already bad.
    from_revision = find_closest_build(options, from_revision)
    assert from_revision, 'Couldn\'t find swarming hashes.'
    failures = runner.check(from_revision)

    if failures:
      to_revision = from_revision
      continue

    return from_revision, to_revision
  assert False, 'Couldn\'t find a good revision.' 


def bisect_into(options, runner, from_revision, to_revision):
  known_good = from_revision
  known_bad = to_revision

  print '- Starting bisection in range %s..%s' % (from_revision[:8], to_revision[:8])
  while True:
    git_range = git('log', '--format=%H', '%s..%s' % (from_revision, to_revision)).splitlines()
    if len(git_range) <= 1:
      return known_good, known_bad

    middle_revision = git_range[len(git_range)/2]
    build_revision = find_closest_build(options, middle_revision, from_revision)

    if build_revision == from_revision:
      # There are no builds in lower half. Skip it and continue.
      from_revision = middle_revision
      continue

    assert build_revision, 'Couldn\'t find swarming hashes.'
    failures = runner.check(build_revision)

    if failures:
      to_revision = build_revision
      known_bad = build_revision
    else:
      from_revision = build_revision
      known_good = build_revision

    print '- Current range %s..%s' % (known_good[:8], known_bad[:8])


def main(args):
  parser = argparse.ArgumentParser(description='')
  parser.add_argument('--gs-prefix',
                      help='')
  parser.add_argument('--to-revision', default='HEAD',
                      help='')
  # Optional for bypassing the backwards bisection.
  parser.add_argument('--from-revision',
                      help='')
  options = parser.parse_args(args)

  # Initialization.
  runner = Runner(options)
  to_revision = git('rev-parse', options.to_revision)

  # First get confidence that this is flaky in to_revision and calibrate the
  # rerun count.
  to_revision = find_closest_build(options, to_revision)
  assert to_revision, 'Couldn\'t find swarming hashes.'
  assert runner.calibrate(to_revision), 'Not enough confidence.'

  if options.from_revision:
    # If --from-revision was passed, bypass backwards bisection, but assert
    # that the revision is failure-free.
    from_revision = git('rev-parse', options.from_revision)
    from_revision = find_closest_build(options, from_revision)
    failures = runner.check(from_revision)
    assert failures == 0, (
        'Detected %d failures with --from-revision=%s' %
        (failures, from_revision)
    )
  else:
    # Bisect back until we find a good revision.
    from_revision, to_revision = bisect_back(
        options, runner, to_revision)

  # Bisect into the good/bad range.
  from_revision, to_revision = bisect_into(
      options, runner, from_revision, to_revision)

  print ('- Bisect concluded https://chromium.googlesource.com/v8/v8/+log/%s..%s' %
         (from_revision[:8], to_revision[:8]))


if __name__ == '__main__':
  sys.exit(main(sys.argv[1:]))
