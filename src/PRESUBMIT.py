# Copyright 2017 the V8 project authors. All rights reserved.')
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""Presubmit script for //v8/src

See http://dev.chromium.org/developers/how-tos/depottools/presubmit-scripts
for more details about the presubmit API built into depot_tools.
"""

import os


def PostUploadHook(cl, change, output_api):
  """git cl upload will call this hook after the issue is created/modified.

  This hook adds extra try bots to the CL description in order to run layout
  tests in addition to CQ try bots, and a noi18n bot if the patch affects Intl.
  """
  output = []
  def is_api_cc(f):
    return 'api.cc' == os.path.split(f.LocalPath())[1]
  if change.AffectedFiles(file_filter=is_api_cc):
    output += output_api.EnsureCQIncludeTrybotsAreAdded(
      cl,
      [
        'master.tryserver.chromium.linux:linux_chromium_rel_ng'
      ],
      'Automatically added layout test trybots to run tests on CQ.')
  def affects_intl(f):
    return 'intl' in f.LocalPath() or 'test262' in f.LocalPath()
  if change.AffectedFiles(file_filter=affects_intl):
    output += output_api.EnsureCQIncludeTrybotsAreAdded(
      cl,
      [
        'master.tryserver.v8:v8_linux_noi18n_rel_ng'
      ],
      'Automatically added noi18n trybots to run tests on CQ.')
  return output
