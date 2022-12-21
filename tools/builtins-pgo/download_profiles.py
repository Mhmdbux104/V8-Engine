#!/usr/bin/env python3

# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.

"""
Download PGO profiles for V8 builtins for the actively checked out version. The
version must be tagged with a valid version string, e.g. `refs/tags/10.9.193` or
`refs/tags/10.9.194.9`.

See argparse documentation for usage details.
"""

import argparse
import os
import pathlib
import re
import shutil
import subprocess
import sys


FILENAME = os.path.basename(sys.argv[0])
PGO_PROFILE_DIR = pathlib.Path(os.path.dirname(sys.argv[0]))
BASE_DIR = PGO_PROFILE_DIR.parents[1]
VERSION_RE = r'(\d+\.){2,3}\d+'


def main():
  args = parse_args()
  check_dependencies(args)
  version = retrieve_version()
  perform_action(version, args)


def parse_args():
  parser = argparse.ArgumentParser(
      description=(
        'Download PGO profiles for V8 builtins for the actively checked out '
        'version.'

      ),
      formatter_class=argparse.RawDescriptionHelpFormatter,
      epilog=(
          'examples:'
          f'\n  {FILENAME} download'
          f'\n  {FILENAME} validate --bucket=v8-builtins-pgo-staging'
          '\n\n'
          'return codes:'
          f'\n  0 - profiles successfully downloaded or validated'
          f'\n  2 - invalid arguments specified, see {FILENAME} --help'
          f'\n  3 - missing dependencies, see stdout for details'
          f'\n  4 - a subprocess failed, see stdout for details'
          f'\n  5 - the current git tag is not a valid version'
      ),      
  )

  parser.add_argument(
      'action',
      choices=['download', 'validate'],
      help=(
          'Download profiles for the actively checked out version. '
          'Alternatively, validate that profiles exist on the remote bucket '
          'without downloading them.'
      ),
  )

  parser.add_argument(
      '--bucket',
      help=(
          'a GCP bucket where PGO profiles are stored. Defaults to '
          'v8-builtins-pgo-profiles.'
      ),
      default='v8-builtins-pgo-profiles',
  )

  return parser.parse_args()


def check_dependencies(args):
  errors = []

  # Check executables
  deps = ['git', 'gsutil']
  for dep in deps:
    if shutil.which(dep) is None:
      errors.append(f'The executable {dep} cannot be found in PATH.')

  # Report errors and quit
  if errors:
    print(f'One or more dependencies are missing while running {FILENAME}:')
    for error in errors:
      print(f'  - {error}')
    sys.exit(3)


def retrieve_version():
  cmd = ['git', '-C', str(BASE_DIR),  'describe', '--tags', '--exact-match']
  tags = _run_cmd(cmd, failure_hint=(
      'Check that your current head revision has a version tag assigned.'))
  for tag in tags.split('\n'):
    match = re.fullmatch(VERSION_RE, tag.strip())
    if match:
      return match.group(0)

  print('No valid version was found within the following tags:')
  print('  ', tags.replace('\n', '\n  '))
  sys.exit(5)


def perform_action(version, args):
  path = f'{args.bucket}/by-version/{version}'

  if args.action == 'download':
    cmd = ['gsutil', 'cp', '-R', f'gs://{path}/*.profile', str(PGO_PROFILE_DIR)]
    failure_hint = (
        'Make sure you have sufficient access rights for the specified bucket, '
        f'and that the profiles exist at https://storage.googleapis.com/{path}.'
    )
  elif args.action == 'validate':
    meta_json = f'{path}/meta.json'
    cmd = ['gsutil', 'stat', f'gs://{meta_json}']
    failure_hint = (
        'Make sure you have sufficient access rights for the specified bucket, '
        f'and that https://storage.googleapis.com/{meta_json} exists.'
    )
  else:
    raise AssertionError(f'Invalid action: {args.action}')

  _run_cmd(cmd, failure_hint=failure_hint)


def _run_cmd(cmd, failure_hint=None):
  """Run a command in a subprocess and return the output.

  If the subprocess fails, print debug information and terminate, e.g.
    The following command did not succeed:
      $ git -C . describe --tags --exact-match
    return code:
      128
    stderr:
      fatal: no tag exactly matches '70bdadce8f79e9ab12b9e8972803aea708fd36e7'
    hint:
      Check that your current head revision has a version tag assigned.  
  """
  result = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
  stdout = result.stdout.decode('utf-8').strip()
  if result.returncode == 0:
    return stdout

  stderr = result.stderr.decode('utf-8').strip()
  message = [
      'The following command did not succeed:',
      f'  $ {" ".join(result.args)}',
  ]
  sections = [
      ('return code', str(result.returncode)),
      ('stdout', stdout),
      ('stderr', stderr),
      ('hint', failure_hint),
  ]
  for label, output in sections:
    if not output:
      continue
    message += [
      f'{label}:',
      "  " + "\n  ".join(output.split("\n"))
    ]

  print('\n'.join(message))
  sys.exit(4)


if __name__ == '__main__':
  main()