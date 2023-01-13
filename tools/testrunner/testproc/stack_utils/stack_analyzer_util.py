#!/usr/bin/env python3
# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import logging
import os
import re
import sys


def fake_clusterfuzz_imports(modules):
  for module in modules:
    sys.modules[module] = __import__('clusterfuzz_fakes')


def pre_clusterfuzz_import():
  local_path = os.path.dirname(os.path.abspath(__file__))
  sys.path.append(local_path)

  fake_clusterfuzz_imports([
      'clusterfuzz._internal.platforms.android',
      'clusterfuzz._internal.google_cloud_utils',
      'clusterfuzz._internal.config.local_config',
  ])


class CustomStackParser:

  def __init__(self):
    pre_clusterfuzz_import()

    from clusterfuzz.stacktraces import StackParser, MAX_CRASH_STATE_FRAMES
    from clusterfuzz.stacktraces import llvm_test_one_input_override
    from clusterfuzz.stacktraces import constants

    self.MAX_CRASH_STATE_FRAMES = MAX_CRASH_STATE_FRAMES
    self.stack_parser = StackParser()
    self.constants = constants
    self.llvm_test_one_input_override = llvm_test_one_input_override
    self.alaysis_failure_states = ['NULL', 'Unknown', '', None]

  def analyze_crash(self, stderr):
    try:
      stderr_analysis = self.stack_parser.parse(stderr)
      self.custom_analyzer(stderr_analysis)
      return {
          "crash_state": stderr_analysis.crash_state.strip(),
          "crash_type": stderr_analysis.crash_type.strip(),
      }
    except Exception as e:
      logging.info(e)
      return {
          "crash_state": "Unknown",
          "crash_type": "Unknown",
      }

  def _custom_san_status(self, stacktrace):
    frames = []
    status = []
    for line in [l.strip() for l in stacktrace.splitlines()]:
      if re.match(r'^\#\d+.*', line):
        start_loc = 1
        end_loc = -1
        split_frame = line.split()
        if len(split_frame) > 2 and split_frame[2] == 'in':
          start_loc = 3
        for idx, item in enumerate(split_frame):
          if re.match(r'.*\:\d+\:\d+$', item):
            end_loc = idx
            break
        frames.append(' '.join(split_frame[start_loc:end_loc]))

    for frame in frames:
      if not self.stack_parser.ignore_stack_frame(
          frame) and len(status) < self.MAX_CRASH_STATE_FRAMES:
        status.append(frame)

    return '\n'.join(status)

  def custom_analyzer(self, crash_info):
    if crash_info.crash_state in self.alaysis_failure_states:
      crash_info.crash_state = self._custom_san_status(
          crash_info.crash_stacktrace) or crash_info.crash_state


class EmptyStackParser:

  def analyze_crash(self, stderr):
    return {}


def create_stack_parser():
  try:
    return CustomStackParser()
  except ImportError as e:
    logging.info(e)
    return EmptyStackParser()
