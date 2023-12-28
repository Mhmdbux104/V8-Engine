// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_UNITTESTS_FUZZTEST_H_
#define V8_UNITTESTS_FUZZTEST_H_

// #define V8_ENABLE_FUZZTEST

#ifdef V8_ENABLE_FUZZTEST
#include "third_party/fuzztest/src/fuzztest/fuzztest.h"
#include "third_party/fuzztest/src/fuzztest/googletest_fixture_adapter.h"

#define V8_FUZZ_SUITE(fuzz_fixture, test_fixture) \
  class fuzz_fixture                              \
      : public fuzztest::PerFuzzTestFixtureAdapter<test_fixture> {}

#define V8_FUZZ_TEST(cls, name) FUZZ_TEST(cls, name)

#define V8_FUZZ_TEST_F(cls, name) FUZZ_TEST_F(cls, name)

#else  // V8_ENABLE_FUZZTEST
#define V8_FUZZ_SUITE(fuzz_fixture, test_fixture) \
  class fuzz_fixture {}

struct _NoFuzz {
  _NoFuzz WithDomains() { return *this; }
};

#define WithDomains(args...) WithDomains()

#define _NO_FUZZ(cls, name) \
  [[maybe_unused]] static _NoFuzz cls##_##name = _NoFuzz()

#define V8_FUZZ_TEST(cls, name) _NO_FUZZ(cls, name)
#define V8_FUZZ_TEST_F(cls, name) _NO_FUZZ(cls, name)

#endif  // V8_ENABLE_FUZZTEST
#endif  // V8_UNITTESTS_FUZZTEST_H_
