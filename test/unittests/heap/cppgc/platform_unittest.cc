// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/platform.h"

#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

TEST(PlatformTest, GetStackStart) { EXPECT_NE(nullptr, GetStackStart()); }

}  // namespace internal
}  // namespace cppgc
