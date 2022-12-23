#!/usr/bin/env python3

# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.

"""
Download PGO profiles for V8 builtins for the currently checked out version. The
version must be tagged with a valid version string, e.g. `refs/tags/10.9.193` or
`refs/tags/10.9.194.9`.

See argparse documentation for usage details.
"""

import argparse
import os
import pathlib
import re
import sys


FILENAME = os.path.basename(sys.argv[0])
PGO_PROFILE_DIR = pathlib.Path(os.path.dirname(sys.argv[0]))
BASE_DIR = PGO_PROFILE_DIR.parents[1]

VERSION_FILE = BASE_DIR / 'include' / 'v8-version.h'
VERSION_RE = r"""#define V8_MAJOR_VERSION (\d+)
#define V8_MINOR_VERSION (\d+)
#define V8_BUILD_NUMBER (\d+)
#define V8_PATCH_LEVEL (\d+)"""

sys.path.append(os.path.join(BASE_DIR, 'third_party', 'depot_tools'))
from download_from_google_storage import Gsutil, GSUTIL_DEFAULT_PATH


def main():
  args = parse_args()
  version = retrieve_version(args)
  download_or_validate(version, args)


def parse_args():
  parser = argparse.ArgumentParser(
      description=(
        f'Download PGO profiles for V8 builtins generated for the version '
        f'defined in {VERSION_FILE}.'
      ),
      formatter_class=argparse.RawDescriptionHelpFormatter,
      epilog='\n'.join([
          f'examples:',
          f'  {FILENAME} download',
          f'  {FILENAME} validate --bucket=v8-builtins-pgo-staging',
          f'',
          f'return codes:',
          f'  0 - profiles successfully downloaded or validated',
          f'  1 - unexpected error, see stdout',
          f'  2 - invalid arguments specified, see {FILENAME} --help',
          f'  3 - gsutil was unable to retrieve data from the bucket'
      ]),
  )

  parser.add_argument(
      'action',
      choices=['download', 'validate'],
      help=(
          'Download profiles for the currently checked out version. '
          'Alternatively, validate that profiles exist on the remote bucket '
          'without downloading them.'
      ),
  )

  parser.add_argument(
      '--bucket',
      help=(
          'a GCP bucket where PGO profiles are stored, defaults to '
          'v8-builtins-pgo-profiles'
      ),
      default='v8-builtins-pgo-profiles',
  )

  parser.add_argument(
      '--version',
      help=(
          'a V8 version (e.g. 11.0.226 or 11.0.226.2) for which profiles '
          'should be downloaded or validated, determine version from v8\'s '
          'version file if not specified'
      ),
  )

  return parser.parse_args()


def retrieve_version(args):
  if args.version:
    return args.version

  with open(VERSION_FILE) as f:
    version_tuple = re.search(VERSION_RE, f.read()).groups(0)

  version_parts = 4
  if version_tuple[3] == '0':
    version_parts = 3

  return '.'.join(version_tuple[:version_parts])


def download_or_validate(version, args):
  path = f'{args.bucket}/by-version/{version}'
  gsutil = Gsutil(GSUTIL_DEFAULT_PATH)

  if args.action == 'download':
    cmd = ['cp', '-R', f'gs://{path}/*.profile', str(PGO_PROFILE_DIR)]
    failure_hint = (
        f'Validate that bucket {args.bucket} is publicly accessible, and that '
        f'the profiles exist at https://storage.googleapis.com/{path}.'
    )
  elif args.action == 'validate':
    meta_json = f'{path}/meta.json'
    cmd = ['stat', f'gs://{meta_json}']
    failure_hint = (
        f'Validate that bucket {args.bucket} is publicly accessible, and that '
        f'https://storage.googleapis.com/{meta_json} exists.'
    )
  else:
    raise AssertionError(f'Invalid action: {args.action}')

  returncode, stdout, stderr = gsutil.check_call(*cmd)
  if returncode == 0:
    return

  message = [
      'The following command did not succeed:',
      f'  $ {" ".join(["gsutil"] + cmd)}',
  ]
  sections = [
      ('return code', str(returncode)),
      ('stdout', stdout.strip()),
      ('stderr', stderr.strip()),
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

  sys.exit(3)


if __name__ == '__main__':
  main()
