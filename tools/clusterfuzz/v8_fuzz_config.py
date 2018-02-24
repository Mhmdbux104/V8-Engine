# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import random
import os

# List of configuration experiments for correctness fuzzing.
# List of <probability>, <1st config name>, <2nd config name>, <2nd d8>.
# Probabilities must add up to 100.
FOOZZIE_EXPERIMENTS = [
  [5, 'ignition', 'ignition_asm', 'd8'],
  [5, 'ignition', 'trusted', 'd8'],
  [5, 'ignition', 'trusted_opt', 'd8'],
  [10, 'ignition', 'slow_path', 'd8'],
  [5, 'ignition', 'slow_path_opt', 'd8'],
  [25, 'ignition', 'ignition_turbo', 'd8'],
  [20, 'ignition', 'ignition_turbo_opt', 'd8'],
  [5, 'ignition_turbo_opt', 'ignition_turbo_opt', 'clang_x86/d8'],
  [5, 'ignition_turbo', 'ignition_turbo', 'clang_x86/d8'],
  [5, 'ignition', 'ignition', 'clang_x86/d8'],
  [5, 'ignition', 'ignition', 'clang_x64_v8_arm64/d8'],
  [5, 'ignition', 'ignition', 'clang_x86_v8_arm/d8'],
]


def make_config(name, rng=None):
  """Returns a configuration for fuzzing implementing BaseConfig below.

  We distinguish between normal and correctness fuzzing with an environment
  variable V8_CORRECTNESS_FUZZER set on the job level.
  """
  if os.environ.get('V8_CORRECTNESS_FUZZER') == 'True':
    return FoozzieConfig(name, rng)
  else:
    return FuzzConfig(name, rng)


class BaseConfig(object):
  """Bass configuration for all fuzzers, providing an API with no-op
  implementations.
  """

  def __init__(self, name, rng=None):
    self.name = name
    self.rng = rng or random.Random()

  def get_flags(self, flags):
    """Flags to be passed to the app under test.

    Args:
      flags: The flags the fuzzer wants to pass to the app.

    Returns: A list of flags.
    """
    return flags

  def app_name(self):
    """The app name set by the job type."""
    return os.getenv('APP_NAME', 'd8')

  def before_test(self):
    return ''

  def after_test(self):
    return ''

  def after_dependencies(self):
    return ''

  def before_section(self):
    return ''

  def after_section(self):
    return ''

  def blacklist_files(self):
    return []

# TODO(machenbach): Implement black/whitelist flags and runtime functions.

class FuzzConfig(BaseConfig):
  """Configuration for normal fuzzing."""
  pass


class FoozzieConfig(BaseConfig):
  """Configuration for correctness fuzzing."""

  def get_flags(self, flags):
    """Randomly chooses a configuration from FOOZZIE_EXPERIMENTS.

    Original flags are ignored.
    # TODO(machenbach): Evaluate how to pass additional flags to the fuzz
    # harness.

    Returns: List of flags to pass to v8_foozzie.py fuzz harness.
    """
    acc = 0
    threshold = self.rng.random() * 100
    for prob, first_config, second_config, second_d8 in FOOZZIE_EXPERIMENTS:
      acc += prob
      if acc > threshold:
        return [
          '--first-config=' + first_config,
          '--second-config=' + second_config,
          '--second-d8=' + second_d8,
        ]
    assert False

  def app_name(self):
    """The fuzzers should act like when fuzzing d8, while the app called
    by clusterfuzz will be the correctness fuzzing harness.
    """
    return 'd8'

  def choose_foozzie_flags(self):
    # TODO(machenbach): Deprecated. Remove after removing on fuzzer side.
    return self.get_flags(self, None)


# TODO(machenbach): Deprecated. Remove after removing on fuzzer side.
Config = FoozzieConfig
