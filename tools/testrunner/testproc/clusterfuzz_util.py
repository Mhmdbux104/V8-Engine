#!/usr/bin/env python3
# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
import sys
import os
import logging


def analyze_crash(stderr):
  try:
    local_path = os.path.dirname(os.path.abspath(__file__))
    sys.path.append(local_path)

    sys.modules['clusterfuzz._internal.platforms.android'] = __import__(
        'clusterfuzz_fakes')
    sys.modules['clusterfuzz._internal.google_cloud_utils'] = __import__(
        'clusterfuzz_fakes')
    sys.modules['clusterfuzz._internal.config.local_config'] = __import__(
        'clusterfuzz_fakes')

    from clusterfuzz.stacktraces import StackParser

    stack_parser = StackParser()
    stderr_analysis = stack_parser.parse(stderr)
    return {
        "crash_state": stderr_analysis.crash_state.strip(),
        "crash_type": stderr_analysis.crash_type.strip(),
    }
  except Exception as e:
    logging.warning(e)
    return {
        "crash_state": "Unknown",
        "crash_type": "Unknown",
    }
