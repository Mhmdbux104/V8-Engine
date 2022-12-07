#!/usr/bin/env python3
# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.


def empty_fn(*args, **kwargs):
  raise 'empty function was used'


kernel_utils, \
storage, \
fetch_artifact, \
settings, \
symbols_downloader, \
= [empty_fn] * 5


class ProjectConfig:

  def get(self):
    pass
