// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8.h"
#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

#include "src/objects/js-objects.h"
#include "src/runtime/repl-mode.h"

namespace v8 {
namespace internal {

using REPLModeTest = TestWithNativeContext;

namespace {

Handle<String> str(Isolate* isolate, const char* in_str) {
  return isolate->factory()->NewStringFromAsciiChecked(in_str);
}

bool DeclareLetUndefined(Isolate* isolate, const char* name) {
  MaybeHandle<Object> result =
      REPLMode::DeclareLet(isolate, str(isolate, name),
                           ReadOnlyRoots(isolate).undefined_value_handle());
  return !result.is_null();
}

bool REPLModeObjectHasName(Isolate* isolate, const char* name) {
  Handle<JSObject> global_repl_object = isolate->global_repl_object();
  return JSReceiver::HasOwnProperty(global_repl_object, str(isolate, name))
      .ToChecked();
}

}  // namespace

TEST_F(REPLModeTest, Declare) {
  DeclareLetUndefined(isolate(), "a");
  EXPECT_TRUE(REPLModeObjectHasName(isolate(), "a"));
}

}  // namespace internal
}  // namespace v8
