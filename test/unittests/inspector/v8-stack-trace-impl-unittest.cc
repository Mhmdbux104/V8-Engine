// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "testing/gtest/include/gtest/gtest.h"

#include <string>
#include "include/v8-inspector.h"
#include "src/inspector/string-16.h"
#include "src/inspector/string-util.h"

namespace v8_inspector {

TEST(V8StackTraceId, InvalidInputYieldsDefault) {
  String16 invalid("invalid");
  V8StackTraceId id(toStringView(invalid));
  EXPECT_EQ(0u, id.id);
  EXPECT_EQ(0u, id.debugger_id.first);
  EXPECT_EQ(0u, id.debugger_id.second);
  EXPECT_EQ(false, id.should_pause);
  std::unique_ptr<StringBuffer> serialized_buffer = id.ToString();
  ASSERT_TRUE(serialized_buffer == nullptr);
}

}  // namespace v8_inspector
