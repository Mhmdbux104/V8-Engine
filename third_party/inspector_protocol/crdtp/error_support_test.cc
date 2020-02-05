// Copyright 2020 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "error_support.h"

#include <string>
#include <vector>

#include "test_platform.h"

namespace v8_crdtp {
TEST(ErrorSupportTest, Empty) {
  ErrorSupport errors;
  EXPECT_TRUE(errors.Errors().empty());
}

TEST(ErrorSupportTest, ErrorInNesting) {
  ErrorSupport errors;
  errors.Push();
  errors.SetName("foo");
  errors.Push();
  errors.SetName("bar");
  errors.AddError("something wrong");
  errors.Pop();
  errors.Pop();
  std::string out(errors.Errors().begin(), errors.Errors().end());
  EXPECT_EQ("foo.bar: something wrong", out);
}
}  // namespace v8_crdtp
