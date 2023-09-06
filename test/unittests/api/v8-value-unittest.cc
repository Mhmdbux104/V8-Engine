// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8-value.h"

#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace v8 {
namespace {

using ValueTest = TestWithContext;

TEST_F(ValueTest, HaveSameHiddenClass) {
  Local<Object> global = context()->Global();
  Local<String> foo = String::NewFromUtf8Literal(isolate(), "foo");
  Local<String> bar = String::NewFromUtf8Literal(isolate(), "bar");
  EXPECT_TRUE(global->SameHiddenClass(global));
  EXPECT_TRUE(foo->SameHiddenClass(bar));
  EXPECT_FALSE(global->SameHiddenClass(foo));
}

}  // namespace
}  // namespace v8
