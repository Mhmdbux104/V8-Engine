# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import ast
import os


SUPPORTED_BUILDER_SPEC_KEYS = [
  'swarming_dimensions',
  'swarming_properties',
  'tests',
]

# This is not an exhaustive list. It only reflects what we currently use. If
# there's need to specify a different dimension, just add it here.
SUPPORTED_SWARMING_DIMENSIONS = [
  'cores'
  'cpu',
  'os',
]

# This is not an exhaustive list. It only reflects what we currently use. If
# there's need to specify a different property, just add it here.
# TODO(machenbach): Add checks for correct values of these properties.
SUPPORTED_SWARMING_PROPERTIES = [
  'expiration',
  'hard_timeout',
  'priority',
]

SUPPORTED_TEST_KEYS = [
  'name',
  'shards',
  'suffix',
  'swarming_dimensions',
  'swarming_properties',
  'test_args',
  'variant',
]

def _CheckKeys(error_msg, src_dict, supported_keys):
  errors = []
  for key in src_dict.keys():
    if key not in supported_keys:
      errors += error_msg('Key "%s" must be one of %s' % (key, supported_keys))
  return errors


def _CheckProperties(error_msg, src_dict, prop_name, supported_keys):
  properties = src_dict.get(prop_name, {})
  if not isinstance(properties, dict):
    return error_msg('Value for %s must be a dict' % prop_name)
  return _CheckKeys(error_msg, properties, supported_keys)


def _CheckTest(error_msg, test):
  if not isinstance(test, dict):
    return error_msg('Each test must be specified with a dict')
  errors = _CheckKeys(error_msg, test, SUPPORTED_TEST_KEYS)
  if not test.get('name'):
    errors += error_msg('A test requires a name')
  errors += _CheckProperties(
        error_msg, test, 'swarming_dimensions',
        SUPPORTED_SWARMING_DIMENSIONS)
  errors += _CheckProperties(
        error_msg, test, 'swarming_properties',
        SUPPORTED_SWARMING_PROPERTIES)

  # TODO(machenbach): Add checks for shards and test_args.
  return errors

def _CheckTestSpec(file_path, raw_pyl):
  def error_msg(msg):
    return ['Error in %s:\n%s' % (file_path, msg)]

  try:
    # Eval python literal file.
    full_test_spec = ast.literal_eval(raw_pyl)
  except SyntaxError as e:
    return error_msg('Pyl parsing failed with:\n%s' % e)

  if not isinstance(full_test_spec, dict):
    return error_msg('Test spec must be a dict')

  errors = []
  for buildername, builder_spec in full_test_spec.iteritems():
    def error_msg(msg):
      return ['Error in %s for builder %s:\n%s' % (file_path, buildername, msg)]

    if not isinstance(buildername, basestring) or not buildername:
      errors += error_msg('Buildername must be a non-empty string')

    if not isinstance(builder_spec, dict) or not builder_spec:
      errors += error_msg('Value must be a non-empty dict')
      continue

    errors += _CheckKeys(error_msg, builder_spec, SUPPORTED_BUILDER_SPEC_KEYS)
    errors += _CheckProperties(
        error_msg, builder_spec, 'swarming_dimensions',
        SUPPORTED_SWARMING_DIMENSIONS)
    errors += _CheckProperties(
        error_msg, builder_spec, 'swarming_properties',
        SUPPORTED_SWARMING_PROPERTIES)

    for test in builder_spec.get('tests', []):
      errors += _CheckTest(error_msg, test)

  return errors


def CheckChangeOnCommit(input_api, output_api):
  results = []
  for file_path in os.listdir(input_api.PresubmitLocalPath()):
    if not file_path.endswith('.pyl'):
      continue
    with open(file_path) as f:
      results += _CheckTestSpec(file_path, f.read())
  return [output_api.PresubmitError(r) for r in results]
