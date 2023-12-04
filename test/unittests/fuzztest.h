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

#define WithDomains(args...) WithDomains(args)

#define V8_FUZZ_TEST(cls, name) FUZZ_TEST(cls, name)

#define V8_FUZZ_TEST_F(cls, name) FUZZ_TEST_F(cls, name)

#else
#define V8_FUZZ_SUITE(fuzz_fixture, test_fixture) \
  class fuzz_fixture {}

struct _NoFuzz {
  _NoFuzz WithDomains() { return *this; }
};

#define WithDomains(args...) WithDomains()

#define V8_FUZZ_TEST(cls, name) \
  [[maybe_unused]] static _NoFuzz cls##name##_ = _NoFuzz()

#define V8_FUZZ_TEST_F(cls, name) \
  [[maybe_unused]] static _NoFuzz cls##name##_ = _NoFuzz()

#endif

#endif  // V8_UNITTESTS_FUZZTEST_H_