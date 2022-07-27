# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""
Contains context resolution function for Fuchsia. 

By having this additional indirection we avoid import errors when Fuchsia
conditional errors do not fetch Fuchsia dependencies (as is the case when
we do not need to build Fuchsia).
"""

import os

BASE_DIR = os.path.normpath(
    os.path.join(
        os.path.dirname(os.path.abspath(__file__)), '..', '..', '..', '..'))

FUCHSIA_DIR = os.path.join(BASE_DIR, 'build', 'fuchsia')


def getFuchsiaContextClass():
  if not os.path.exists(FUCHSIA_DIR):
    return None
  from .context import FuchsiaOSContext
  return FuchsiaOSContext
