#!/usr/bin/env python3

# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.

"""
Download PGO profiles for V8 builtins. The version is pulled from V8's version
file (include/v8-version.h).

See argparse documentation for usage details.
"""

import argparse
import os
import pathlib
import re
import sys


DEFAULT_BUCKET = 'chromium-v8-builtins-pgo'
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
  perform_action(version, args)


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
          f'  {FILENAME} validate --bucket=chromium-v8-builtins-pgo-staging',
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
          'download or validate profiles for the currently checked out version'
      ),
  )

  parser.add_argument(
      '--bucket',
      help=(
          f'look for profiles in this bucket, defaults to {DEFAULT_BUCKET}'
      ),
      default=DEFAULT_BUCKET,
  )

  parser.add_argument(
      '--version',
      help=(
          'download (or validate) profiles for this version (e.g. 11.0.226.0 '
          'or 11.0.226.2), defaults to the version in v8\'s version file'
      ),
  )

  return parser.parse_args()


def retrieve_version(args):
  if args.version:
    return args.version

  with open(VERSION_FILE) as f:
    version_tuple = re.search(VERSION_RE, f.read()).groups(0)
    return '.'.join(version_tuple)


def perform_action(version, args):
  path = f'{args.bucket}/by-version/{version}'

  if args.action == 'download':
    cmd = ['cp', '-R', f'gs://{path}/*.profile', str(PGO_PROFILE_DIR)]
    failure_hint = (
        f'Validate that bucket {path.split("/")[0]} is publicly accessible and '
        f'profiles exist at https://storage.googleapis.com/{path}.'
    )
    call_gsutil(cmd, failure_hint)
    return

  if args.action == 'validate':
    meta_json = f'{path}/meta.json'
    cmd = ['stat', f'gs://{meta_json}']
    failure_hint = (
        f'Validate that bucket {path.split("/")[0]} is publicly accessible and '
        f'https://storage.googleapis.com/{meta_json} exists.'
    )
    call_gsutil(cmd, failure_hint)
    return

  raise AssertionError(f'Invalid action: {args.action}')


def call_gsutil(cmd, failure_hint):
  # Load gsutil from depot tools, and execute command
  gsutil = Gsutil(GSUTIL_DEFAULT_PATH)
  returncode, stdout, stderr = gsutil.check_call(*cmd)
  if returncode == 0:
    return

  # Print a user-friendly error message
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

  # TODO(alexschulze): The GCP bucket is not yet publicly accessible (see
  # crbug/1403456). To test the end-to-end integration of this script within
  # gclient, we return 0 even if no profiles can be downloaded.
  # sys.exit(3)
  sys.exit(0)


if __name__ == '__main__':
  main()
