// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/factory.h"
#include "src/objects-inl.h"
#include "src/regexp/jsregexp.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {

using RegexMemoryTest = TestWithNativeContext;

// Tests that this fails with an OOM (Rather than some DCHECK).
TEST_F(RegexMemoryTest, ThrowsOOM) {
  ASSERT_DEATH_IF_SUPPORTED(
      {
        RunJS(R"js("".match(/\B\b\B\b\B\b\B\b\B\b\B\b\B\b\B\b\B\b\B\b\B/);)js");
      },
      "Fatal javascript OOM in CALL_AND_RETRY_LAST");
}

}  // namespace internal
}  // namespace v8
