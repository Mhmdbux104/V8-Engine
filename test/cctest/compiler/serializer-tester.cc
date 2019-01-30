// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Serializer tests don't make sense in lite mode, as it doesn't gather
// IC feedback.
#ifndef V8_LITE_MODE

#include "test/cctest/compiler/serializer-tester.h"

#include "src/api-inl.h"
#include "src/compiler/serializer-for-background-compilation.h"
#include "src/compiler/zone-stats.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {
namespace compiler {

SerializerTester::SerializerTester(const char* source)
    : canonical_(main_isolate()) {
  // The tests only make sense in the context of concurrent compilation.
  FLAG_concurrent_inlining = true;
  // The tests don't make sense when optimizations are turned off.
  FLAG_opt = true;
  // We need the IC to feed it to the serializer.
  FLAG_use_ic = true;
  // We need manual control over when a given function is optimized.
  FLAG_always_opt = false;

  Handle<JSFunction> function = Handle<JSFunction>::cast(v8::Utils::OpenHandle(
      *v8::Local<v8::Function>::Cast(CompileRun(source))));
  Optimize(function, main_zone(), main_isolate(), 0, &broker_);
  function_ = JSFunctionRef(broker_, function);
}

TEST(SerializeEmptyFunction) {
  SerializerTester tester("(function() { function f() {}; return f; })();");
  CHECK(tester.function().shared().IsSerializedForCompilation(
      tester.function().feedback_vector()));
}

void CheckForSerializedInlinee(const char* source) {
  SerializerTester tester(source);
  JSFunctionRef f = tester.function();
  CHECK(f.shared().IsSerializedForCompilation(f.feedback_vector()));

  MaybeHandle<Object> g_obj = Execution::Call(
      tester.isolate(), tester.function().object(),
      tester.isolate()->factory()->undefined_value(), 0, nullptr);
  Handle<Object> g;
  Handle<JSFunction> g_func;
  CHECK(g_obj.ToHandle(&g));

  g_func = Handle<JSFunction>::cast(g);
  SharedFunctionInfoRef sfi_ref(tester.broker(),
                                handle(g_func->shared(), tester.isolate()));
  FeedbackVectorRef fv_ref(tester.broker(),
                           handle(g_func->feedback_vector(), tester.isolate()));
  CHECK(sfi_ref.IsSerializedForCompilation(fv_ref));
}

TEST(SerializeInlinedClosure) {
  CheckForSerializedInlinee(
      "(function() { function f() {"
      "  return (function g(){ return g; })();"
      "}; f(); return f; })();");
}

TEST(SerializeInlinedFunction) {
  CheckForSerializedInlinee(
      "(function() { function g() {}; function f() {"
      "  g(); return g;"
      "}; f(); return f; })();");
}
}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_LITE_MODE
