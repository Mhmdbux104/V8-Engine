# Copyright 2014 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

{
  'targets': [
    {
      'target_name': 'googletest',
      'toolsets': ['host', 'target'],
      'type': 'static_library',
      'sources': [
        'src/googletest/include/gtest/gtest-death-test.h',
        'src/googletest/include/gtest/gtest-message.h',
        'src/googletest/include/gtest/gtest-param-test.h',
        'src/googletest/include/gtest/gtest-printers.h',
        'src/googletest/include/gtest/gtest-spi.h',
        'src/googletest/include/gtest/gtest-test-part.h',
        'src/googletest/include/gtest/gtest-typed-test.h',
        'src/googletest/include/gtest/gtest.h',
        'src/googletest/include/gtest/gtest_pred_impl.h',
        'src/googletest/include/gtest/internal/gtest-death-test-internal.h',
        'src/googletest/include/gtest/internal/gtest-filepath.h',
        'src/googletest/include/gtest/internal/gtest-internal.h',
        'src/googletest/include/gtest/internal/gtest-linked_ptr.h',
        'src/googletest/include/gtest/internal/gtest-param-util-generated.h',
        'src/googletest/include/gtest/internal/gtest-param-util.h',
        'src/googletest/include/gtest/internal/gtest-port.h',
        'src/googletest/include/gtest/internal/gtest-string.h',
        'src/googletest/include/gtest/internal/gtest-tuple.h',
        'src/googletest/include/gtest/internal/gtest-type-util.h',
        'src/googletest/src/gtest-death-test.cc',
        'src/googletest/src/gtest-filepath.cc',
        'src/googletest/src/gtest-internal-inl.h',
        'src/googletest/src/gtest-port.cc',
        'src/googletest/src/gtest-printers.cc',
        'src/googletest/src/gtest-test-part.cc',
        'src/googletest/src/gtest-typed-test.cc',
        'src/googletest/src/gtest.cc',
      ],
      'sources!': [
        'src/googletest/src/gtest-all.cc',  # Not needed by our build.
      ],
      'include_dirs': [
        'src/googletest',  # Some files include "src/gtest-internal-inl.h".
        'src/googletest/include',
      ],
      'dependencies': [
        'googletest_prod',
      ],
      'defines': [
        # Chromium always links googletest statically, so no API qualifier is
        # necessary. The definition in gtest-port.h at the time of this writing
        # causes crashes in content_browsertests.
        "GTEST_API_=",

        # In order to allow regex matches in gtest to be shared between Windows
        # and other systems, we tell gtest to always use its internal engine.
        "GTEST_HAS_POSIX_RE=0",
        "GTEST_LANG_CXX11=1",

        # ::testing::Combine, which is heavily used in Chromium, is gated on
        # tr1::tuple. Upstream avoids using tr1::tuple on Visual Studio 2017+,
        # because it causes warnings. We'll take (and ignore) the warnings to keep
        # our ::testing::Combine.
        "GTEST_HAS_TR1_TUPLE=1",
      ],
      'all_dependent_settings': {
        'defines': [
          "GTEST_API_=",
          'GTEST_HAS_POSIX_RE=0',
          'GTEST_LANG_CXX11=1',
          "GTEST_HAS_TR1_TUPLE=1",
        ],
        # Gtest headers need to be able to find themselves.
        'include_dirs': [
          'src/googletest/include',
        ],
        'msvs_disabled_warnings': [4800],  # Unused variable warning.
      },
    },
    {
      'target_name': 'googletest_main',
      'type': 'static_library',
      'dependencies': [
        'googletest',
      ],
      'sources': [
        'src/googletest/src/gtest_main.cc',
      ],
    },
    {
      'target_name': 'googletest_prod',
      'toolsets': ['host', 'target'],
      'type': 'none',
      'sources': [
        'src/googletest/include/gtest/gtest_prod.h',
      ],
    },
  ],
}
