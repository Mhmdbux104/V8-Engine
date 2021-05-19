// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/flags/flags.h"
#include "test/cctest/compiler/node-observer-tester.h"
#include "test/cctest/test-api.h"
#include "test/common/wasm/flag-utils.h"

namespace v8 {
namespace internal {
namespace compiler {

void CompileRunWithNodeObserver(const std::string& js_code,
                                int32_t expected_result,
                                IrOpcode::Value initial_call_opcode,
                                IrOpcode::Value updated_call_opcode) {
  LocalContext env;
  v8::Isolate* isolate = env->GetIsolate();
  v8::HandleScope scope(isolate);

  // Note: Make sure to not capture stack locations (e.g. `this`) here since
  // these lambdas are executed on another thread.
  ModificationObserver apply_call_observer(
      [initial_call_opcode](const Node* node) {
        CHECK_EQ(initial_call_opcode, node->opcode());
      },
      [updated_call_opcode](
          const Node* node,
          const ObservableNodeState& old_state) -> NodeObserver::Observation {
        if (updated_call_opcode == node->opcode()) {
          return NodeObserver::Observation::kContinue;
        } else {
          CHECK_EQ(IrOpcode::kCall, node->opcode());
          return NodeObserver::Observation::kStop;
        }
      });

  {
    ObserveNodeScope scope(reinterpret_cast<i::Isolate*>(isolate),
                           &apply_call_observer);

    FlagScope<bool> allow_natives_syntax(&i::FLAG_allow_natives_syntax, true);
    FlagScope<bool> optimize_apply(&i::FLAG_turbo_optimize_apply, true);

    v8::Local<v8::Value> result_value = CompileRun(js_code.c_str());

    CHECK(result_value->IsNumber());
    int32_t result =
        ConvertJSValue<int32_t>::Get(result_value, env.local()).ToChecked();
    CHECK_EQ(result, expected_result);
  }
}

TEST(ReduceJSCallWithArrayLike) {
  CompileRunWithNodeObserver(
      "function sum_js3(a, b, c) { return a + b + c; }"
      "function foo(val) {"
      "return %ObserveNode(sum_js3.apply(null, [ val % 999, val % 999, val ]));"
      "}"
      "%PrepareFunctionForOptimization(foo);"
      "foo(42);"
      "foo(42);"
      "%OptimizeFunctionOnNextCall(foo);"
      "foo(42)",
      126, IrOpcode::kJSCall,
      IrOpcode::kJSCall);  // not JSCallWithArrayLike
}

TEST(ReduceJSCallWithSpread) {
  CompileRunWithNodeObserver(
      "function sum_js3(a, b, c) { return a + b + c; }"
      "function foo(val) {"
      "  const numbers = [val % 999, val % 999, val];"
      "  return %ObserveNode(sum_js3(...numbers));"
      "}"
      "%PrepareFunctionForOptimization(foo);"
      "foo(42);"
      "foo(42);"
      "%OptimizeFunctionOnNextCall(foo);"
      "foo(42)",
      126, IrOpcode::kJSCallWithSpread,
      IrOpcode::kJSCall);  // not JSCallWithSpread
}
/*
TEST(ReduceJSConstructWithArrayLike) {
  CompileRunWithNodeObserver(
      "function Sum3(a, b, c) {"
      "  this.result_ = a + b + c;"
      "}"
      "function foo(val) {"
      "  const numbers = [val % 999, val % 999, val];"
      "  let sum3 = %ObserveNode(Reflect.construct(Sum3, numbers));"
      "  return sum3.result_;"
      "}"
      "%PrepareFunctionForOptimization(foo);"
      "foo(42);"
      "foo(42);"
      "%OptimizeFunctionOnNextCall(foo);"
      "foo(42)",
      126, IrOpcode::kJSCall,
      IrOpcode::kJSConstruct);  // not JSConstructWithArrayLike
}

TEST(ReduceJSConstructWithSpread) {
  CompileRunWithNodeObserver(
      "function Sum3(a, b, c) {"
      "  this.result_ = a + b + c;"
      "}"
      "function foo(val) {"
      "  const numbers = [val % 999, val % 999, val];"
      "  let sum3 = %ObserveNode(new Sum3(...numbers));"
      "  return sum3.result_;"
      "}"
      "%PrepareFunctionForOptimization(foo);"
      "foo(42);"
      "foo(42);"
      "%OptimizeFunctionOnNextCall(foo);"
      "foo(42)",
      126, IrOpcode::kJSConstructWithSpread,
      IrOpcode::kJSConstruct);  // not JSConstructWithSpread
}
*/
TEST(ReduceJSCreateClosure) {
  CompileRunWithNodeObserver(
      "function foo_closure() {"
      "  return function(a, b, c) {"
      "    return a + b + c;"
      "  }"
      "}"
      "function foo(val) {"
      "  return %ObserveNode(foo_closure().apply(null, "
      "[val % 999, val % 999, val]));"
      "}"
      "%PrepareFunctionForOptimization(foo_closure);"
      "%PrepareFunctionForOptimization(foo);"
      "foo(42);"
      "foo(42);"
      "%OptimizeFunctionOnNextCall(foo_closure);"
      "%OptimizeFunctionOnNextCall(foo);"
      "foo(42)",
      126, IrOpcode::kJSCall,
      IrOpcode::kJSCall);  // not JSCallWithArrayLike
}

TEST(ReduceJSCreateBoundFunction) {
  CompileRunWithNodeObserver(
      "function foo_bind() {"
      "  return function(a, b, c) {"
      "    return this.x + a + b + c;"
      "  }.bind({ x: 0 });"
      "}"
      "function foo(val) {"
      "  return %ObserveNode(foo_bind().apply(null, "
      "[val % 999, val % 999, val]));"
      "}"
      "%PrepareFunctionForOptimization(foo_bind);"
      "%PrepareFunctionForOptimization(foo);"
      "foo(42);"
      "foo(42);"
      "%OptimizeFunctionOnNextCall(foo_bind);"
      "%OptimizeFunctionOnNextCall(foo);"
      "foo(42)",
      126, IrOpcode::kJSCall,
      IrOpcode::kJSCall);  // not JSCallWithArrayLike
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
