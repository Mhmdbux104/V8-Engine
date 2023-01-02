#!/usr/bin/env python3

# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.

"""
Download PGO profiles for V8 builtins. The version is determined by the version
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

  # TODO(alexschulze): This script expects the profile bucket to be publicly
  # available. http://crbug/1403456 keeps track of this. Till then, the --fake
  # flag downloads some public Chromium profiles without any effect.
  parser.add_argument(
      '--fake',
      help=(
          'use a publicly available file for test purposes (ok - file exists, '
          'fail - profile does not exist)'
      ),
      choices=['ok', 'fail'],
  )

  return parser.parse_args()


def retrieve_version(args):
  if args.version:
    return args.version

  with open(VERSION_FILE) as f:
    version_tuple = re.search(VERSION_RE, f.read()).groups(0)

  return '.'.join(version_tuple)


def download_or_validate(version, args):
  path = f'{args.bucket}/by-version/{version}'
  cmd = None

  # TODO(alexschulze): Remove after the final bucket is publicly accessible (see
  # crbug/1403456).  
  if args.fake == 'ok':
    path = (
        'chromium-optimization-profiles/pgo_profiles/chrome-android32-4664'
        '-1633731597-ce206a3787bc3ab545facf57b4fa94a264aa7a05.profdata')
  elif args.fake == 'fail':
    path = 'chromium-optimization-profiles/pgo_profiles/404.profdata'

  if args.fake and args.action == 'download':
    cmd = ['cp', '-R', f'gs://{path}', '/tmp']
    failure_hint = (
        f'Validate that bucket {path.split("/")[0]} is publicly accessible, '
        f'and that the profiles exist at https://storage.googleapis.com/{path}.'
    )
  elif args.fake and args.action == 'validate':
    cmd = ['stat', f'gs://{path}']
    failure_hint = (
        f'Validate that bucket {path.split("/")[0]} is publicly accessible, '
        f'and that https://storage.googleapis.com/{path} exists.'
    )
  # / TODO(alexschulze)

  elif args.action == 'download':
    cmd = ['cp', '-R', f'gs://{path}/*.profile', str(PGO_PROFILE_DIR)]
    failure_hint = (
        f'Validate that bucket {path.split("/")[0]} is publicly accessible, '
        f'and that the profiles exist at https://storage.googleapis.com/{path}.'
    )
  elif args.action == 'validate':
    meta_json = f'{path}/meta.json'
    cmd = ['stat', f'gs://{meta_json}']
    failure_hint = (
        f'Validate that bucket {path.split("/")[0]} is publicly accessible, '
        f'and that https://storage.googleapis.com/{meta_json} exists.'
    )
  else:
    raise AssertionError(f'Invalid action: {args.action}')

  gsutil = Gsutil(GSUTIL_DEFAULT_PATH)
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
