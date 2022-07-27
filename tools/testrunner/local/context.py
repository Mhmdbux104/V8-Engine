# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from contextlib import contextmanager
from testrunner.local.command import AndroidOSContext, LinuxContext, WindowsContext
from testrunner.local.fuchsia.presence import getFuchsiaContextClass


# TODO(liviurau): Add documentation with diagrams to describe how context and
# its components gets initialized and eventually teared down and how does it
# interact with both tests and underlying platform specific concerns.
def find_os_context_factory(target_os):
  registry = dict(
      android=AndroidOSContext,
      windows=WindowsContext,
      fuchsia=getFuchsiaContextClass())
  default = LinuxContext
  return registry.get(target_os, default)


@contextmanager
def os_context(target_os, options):
  factory = find_os_context_factory(target_os)
  context = factory()
  with context.context(options):
    yield context
