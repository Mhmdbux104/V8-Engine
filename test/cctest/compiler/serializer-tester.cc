// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/cctest/compiler/serializer-tester.h"

#include "src/api-inl.h"
#include "src/compiler/serializer-for-background-compilation.h"
#include "src/compiler/zone-stats.h"
#include "src/zone/zone.h"

// TODO(mslekova): Remove the following includes once the FeedbackVectorRef
// is accessible through the JSFunctionRef.
#include "src/feedback-vector.h"
#include "src/handles-inl.h"
#include "src/objects/js-objects-inl.h"

namespace v8 {
namespace internal {
namespace compiler {

SerializerTester::SerializerTester(const char* source)
    : canonical_(main_isolate()) {
  FLAG_concurrent_inlining = true;
  function_ = Handle<JSFunction>::cast(v8::Utils::OpenHandle(
      *v8::Local<v8::Function>::Cast(CompileRun(source))));
  Optimize(function_, main_zone(), main_isolate(), 0, &broker_);
}

FeedbackVectorRef SerializerTester::feedback_vector() {
  return FeedbackVectorRef(
      broker_, handle(function_->feedback_vector(), main_isolate()));
}

TEST(SerializeEmptyFunction) {
  SerializerTester tester("(function() { function f() {}; return f; })();");
  CHECK(tester.function().shared().IsSerializedForCompilation(
      tester.feedback_vector()));
}
}  // namespace compiler
}  // namespace internal
}  // namespace v8
