#!/usr/bin/env python3
# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import logging
import os
import sys


class CustomStackParser:
  stack_parser = None

  def __init__(self):
    local_path = os.path.dirname(os.path.abspath(__file__))
    sys.path.append(local_path)

    self.fake_clusterfuzz_imports([
        'clusterfuzz._internal.platforms.android',
        'clusterfuzz._internal.google_cloud_utils',
        'clusterfuzz._internal.config.local_config',
    ])

    from clusterfuzz.stacktraces import StackParser

    self.stack_parser = StackParser()

  def fake_clusterfuzz_imports(self, modules):
    for module in modules:
      sys.modules[module] = __import__('clusterfuzz_fakes')


def analyze_crash(stderr):
  try:
    stack_parser = CustomStackParser().stack_parser
    stderr_analysis = stack_parser.parse(stderr)
    return {
        "crash_state": stderr_analysis.crash_state.strip(),
        "crash_type": stderr_analysis.crash_type.strip(),
    }
  except ImportError as e:
    logging.warning(e)
    return {}
  except Exception as e:
    logging.warning(e)
    return {
        "crash_state": "Unknown",
        "crash_type": "Unknown",
    }
