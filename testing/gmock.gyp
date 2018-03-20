# Copyright 2014 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

{
  'targets': [
    {
      'target_name': 'gmock',
      'type': 'static_library',
      'dependencies': [
        '../third_party/googletest/googlemock.gyp:googlemock',
      ],
      'sources': [
        'gmock/include/gmock/gmock-actions.h',
        'gmock/include/gmock/gmock-generated-function-mockers.h',
        'gmock/include/gmock/gmock-matchers.h',
        'gmock/include/gmock/gmock.h',
        'gmock-support.h',  # gMock helpers
      ],
      'conditions': [
        ['want_separate_host_toolset==1', {
          'toolsets': ['host', 'target'],
        }, {
          'toolsets': ['target'],
        }],
      ],
    },
    {
      'target_name': 'gmock_main',
      'type': 'static_library',
      'dependencies': [
        '../third_party/googletest/googlemock.gyp:googlemock_main',
      ],
    },
  ],
}
