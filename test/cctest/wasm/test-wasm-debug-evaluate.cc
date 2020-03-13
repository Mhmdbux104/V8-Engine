// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <initializer_list>

#include "src/api/api-inl.h"
#include "src/base/logging.h"
#include "src/codegen/assembler-inl.h"
#include "src/compiler/heap-refs.h"
#include "src/debug/debug-evaluate.h"
#include "src/debug/debug-interface.h"
#include "src/diagnostics/disassembler.h"
#include "src/execution/frames-inl.h"
#include "src/objects/js-objects.h"
#include "src/objects/property-descriptor.h"
#include "src/utils/utils.h"
#include "src/wasm/compilation-environment.h"
#include "src/wasm/module-decoder.h"
#include "src/wasm/value-type.h"
#include "src/wasm/wasm-constants.h"
#include "src/wasm/wasm-debug-evaluate.h"
#include "src/wasm/wasm-debug.h"
#include "src/wasm/wasm-interpreter.h"
#include "src/wasm/wasm-module-builder.h"
#include "src/wasm/wasm-module.h"
#include "src/wasm/wasm-objects-inl.h"
#include "src/wasm/wasm-opcodes.h"
#include "src/wasm/wasm-tier.h"
#include "test/cctest/cctest.h"
#include "test/cctest/compiler/value-helper.h"
#include "test/cctest/wasm/wasm-run-utils.h"
#include "test/common/wasm/test-signatures.h"
#include "test/common/wasm/wasm-macro-gen.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {
template <typename... FunctionArgsT>
class TestCode {
 public:
  TestCode(WasmRunnerBase* runner, std::initializer_list<byte> code)
      : compiler_(&runner->NewFunction<FunctionArgsT...>()), code_(code) {
    compiler_->Build(code.begin(), code.end());
  }

  uint32_t FindReturn() const {
    for (auto i = code_.begin(); i != code_.end();
         i += OpcodeLength(&*i, &*code_.end())) {
      if (*i == kExprReturn) {
        return static_cast<uint32_t>(std::distance(code_.begin(), i));
      }
    }
    UNREACHABLE();
  }

  Handle<BreakPoint> BreakOnReturn(WasmRunnerBase* runner) {
    uint32_t byte_offset = FindReturn();

    int function_index = compiler_->function_index();
    int func_offset =
        runner->builder().GetFunctionAt(function_index)->code.offset();
    int code_offset = func_offset + byte_offset;

    Handle<WasmInstanceObject> instance = runner->builder().instance_object();
    Handle<Script> script(instance->module_object().script(),
                          runner->main_isolate());
    static int break_index = 0;
    Handle<BreakPoint> break_point =
        runner->main_isolate()->factory()->NewBreakPoint(
            break_index++, runner->main_isolate()->factory()->empty_string());
    CHECK(WasmScript::SetBreakPoint(script, &code_offset, break_point));
    int set_byte_offset = code_offset - func_offset;
    // Also set breakpoint on the debug info of the instance directly, since
    // the instance chain is not setup properly in tests.
    Handle<WasmDebugInfo> debug_info =
        WasmInstanceObject::GetOrCreateDebugInfo(instance);
    WasmDebugInfo::SetBreakpoint(debug_info, function_index, set_byte_offset);

    return break_point;
  }

  int function_index() const { return compiler_->function_index(); }

  MaybeHandle<Object> Run(WasmRunnerBase* runner) {
    Isolate* isolate = runner->main_isolate();
    Handle<JSFunction> fun_wrapper =
        runner->builder().WrapCode(function_index());
    Handle<Object> global(isolate->context().global_object(), isolate);
    return Execution::Call(isolate, fun_wrapper, global, 0, nullptr);
  }

 private:
  WasmFunctionCompiler* compiler_;
  std::vector<byte> code_;
};

static FunctionSig* CreateSig(
    Zone* zone, MachineType return_type,
    Vector<MachineType> param_types) {  // Stolen from wasmrunnerbase
  int return_count = return_type.IsNone() ? 0 : 1;
  int param_count = param_types.length();

  // Allocate storage array in zone.
  ValueType* sig_types = zone->NewArray<ValueType>(return_count + param_count);

  // Convert machine types to local types, and check that there are no
  // MachineType::None()'s in the parameters.
  int idx = 0;
  if (return_count) sig_types[idx++] = ValueTypes::ValueTypeFor(return_type);
  for (MachineType param : param_types) {
    CHECK_NE(MachineType::None(), param);
    sig_types[idx++] = ValueTypes::ValueTypeFor(param);
  }
  return new (zone) FunctionSig(return_count, param_count, sig_types);
}

template <typename ReturnType, typename... ParamTypes>
static FunctionSig* CreateSig(Zone* zone) {
  std::array<MachineType, sizeof...(ParamTypes)> param_machine_types{
      {MachineTypeForC<ParamTypes>()...}};
  Vector<MachineType> param_vec(param_machine_types.data(),
                                param_machine_types.size());
  return CreateSig(zone, MachineTypeForC<ReturnType>(), param_vec);
}

class WasmEvaluatorBuilder {
 public:
  explicit WasmEvaluatorBuilder(ExecutionTier execution_tier,
                                uint32_t min_memory = 1,
                                uint32_t max_memory = 1)
      : zone_(&allocator_, ZONE_NAME), builder_(&zone_) {
    fGetMemory =
        addImport<11, void, uint32_t, uint32_t, uint32_t>("__getMemory");
    wasmEval_ = builder_.AddFunction(CreateSig<uint32_t>(&zone_));
    wasmEval_->SetName({"wasm_format", 11});
    builder_.AddExport({"wasm_format", 11}, wasmEval_);
    builder_.SetMinMemorySize(min_memory);
    builder_.SetMaxMemorySize(max_memory);
  }

  template <int N, typename ReturnT, typename... ArgTs>
  uint32_t addImport(const char name[N]) {
    return builder_.AddImport({name, N}, CreateSig<ReturnT, ArgTs...>(&zone_));
  }

  void push_back(std::initializer_list<byte> code) {
    wasmEval_->EmitCode(code.begin(), static_cast<uint32_t>(code.size()));
  }

  void getMemory(std::initializer_list<byte> args) {
    push_back(args);
    push_back({WASM_CALL_FUNCTION0(wasmEval_->func_index())});
  }

  auto bytes() {
    ZoneBuffer bytes(&zone_);
    builder_.WriteTo(&bytes);
    return bytes;
  }

 private:
  v8::internal::AccountingAllocator allocator_;
  Zone zone_;
  WasmModuleBuilder builder_;
  uint32_t fGetMemory = 0;
  WasmFunctionBuilder* wasmEval_;
};

class WasmBreakHandler : public debug::DebugDelegate {
 public:
  struct EvaluationResult {
    MaybeHandle<String> Result;
    Maybe<std::string> Error = Nothing<std::string>();
  };

  WasmBreakHandler(Isolate* isolate, WasmEvaluatorBuilder* evaluator)
      : isolate_(isolate),
        evaluator_bytes_(evaluator->bytes()),
        result_(Nothing<EvaluationResult>()) {
    v8::debug::SetDebugDelegate(reinterpret_cast<v8::Isolate*>(isolate_), this);
  }

  ~WasmBreakHandler() override {
    v8::debug::SetDebugDelegate(reinterpret_cast<v8::Isolate*>(isolate_),
                                nullptr);
  }

  const Maybe<EvaluationResult>& result() const { return result_; }

 private:
  Isolate* isolate_;
  ZoneBuffer evaluator_bytes_;
  Maybe<EvaluationResult> result_;

  void BreakProgramRequested(v8::Local<v8::Context> paused_context,
                             const std::vector<int>&) override {
    // Check the current position.
    StackTraceFrameIterator frame_it(isolate_);

    auto summ = FrameSummary::GetTop(frame_it.frame()).AsWasmInterpreted();
    Handle<WasmInstanceObject> instance = summ.wasm_instance();
    auto frame =
        instance->debug_info().GetInterpretedFrame(frame_it.frame()->fp(), 0);

    Maybe<std::string> error_message = Nothing<std::string>();
    auto result_message = v8::internal::wasm::DebugEvaluate(
        {evaluator_bytes_.begin(), evaluator_bytes_.size()}, instance,
        std::move(frame), &error_message);

    if (isolate_->has_pending_exception()) {
      isolate_->pending_exception().Print(std::cerr);
      CHECK(result_message.is_null());
      CHECK(error_message.IsJust());
      isolate_->clear_pending_exception();
    }

    result_ = Just<EvaluationResult>({result_message, error_message});
  }
};

WASM_COMPILED_EXEC_TEST(WasmDebugEvaluate_CompileFailed) {
  WasmRunner<int> runner(execution_tier);
  runner.builder().AddMemoryElems<int32_t>(64);

  TestCode<int> code(&runner, {WASM_RETURN1(WASM_I32V_1(32))});

  WasmEvaluatorBuilder evaluator(execution_tier);
  // Create a module that doesn't compile by missing the END bytecode
  evaluator.push_back({WASM_RETURN1(WASM_I32V_1(33))});

  code.BreakOnReturn(&runner);

  Isolate* isolate = runner.main_isolate();
  WasmBreakHandler BreakHandler(isolate, &evaluator);
  CHECK(!code.Run(&runner).is_null());

  WasmBreakHandler::EvaluationResult result = BreakHandler.result().ToChecked();
  CHECK(result.Result.is_null());
  CHECK(!result.Error.IsNothing());
  CHECK_NE(result.Error.ToChecked().find(
               "function body must end with \"end\" opcode"),
           std::string::npos);
}

WASM_COMPILED_EXEC_TEST(WasmDebugEvaluate_InstantiateFailed) {
  WasmRunner<int> runner(execution_tier);
  runner.builder().AddMemoryElems<int32_t>(64);

  TestCode<int> code(&runner, {WASM_RETURN1(WASM_I32V_1(32))});

  WasmEvaluatorBuilder evaluator(execution_tier);
  evaluator.push_back({WASM_RETURN1(WASM_I32V_1(33)), WASM_END});
  evaluator.addImport<14, void>("missing_import");

  code.BreakOnReturn(&runner);

  Isolate* isolate = runner.main_isolate();
  WasmBreakHandler BreakHandler(isolate, &evaluator);
  CHECK(!code.Run(&runner).is_null());

  WasmBreakHandler::EvaluationResult result = BreakHandler.result().ToChecked();
  CHECK(result.Result.is_null());
  CHECK(!result.Error.IsNothing());
  CHECK_NE(result.Error.ToChecked().find("function=\"missing_import\" error: "
                                         "function import requires a callable"),
           std::string::npos);
}

WASM_COMPILED_EXEC_TEST(WasmDebugEvaluate_ExecuteFailed_SEGV) {
  WasmRunner<int> runner(execution_tier);
  runner.builder().AddMemoryElems<int32_t>(64);

  TestCode<int> code(&runner, {WASM_RETURN1(WASM_I32V_1(32))});

  // Create a module that doesn't compile by missing the END bytecode
  WasmEvaluatorBuilder evaluator(execution_tier);
  // Load 1 byte from an address that's too high
  evaluator.getMemory(
      {WASM_I32V_1(32), WASM_I32V_1(1), WASM_I32V_3((1 << 16) + 1)});
  evaluator.push_back({WASM_RETURN1(WASM_I32V_1(33)), WASM_END});

  code.BreakOnReturn(&runner);

  Isolate* isolate = runner.main_isolate();
  WasmBreakHandler BreakHandler(isolate, &evaluator);
  CHECK(!code.Run(&runner).is_null());

  WasmBreakHandler::EvaluationResult result = BreakHandler.result().ToChecked();
  CHECK(result.Result.is_null());
  CHECK(!result.Error.IsNothing());
  CHECK_NE(
      result.Error.ToChecked().find("Illegal access to out-of-bounds memory"),
      std::string::npos);
}

WASM_COMPILED_EXEC_TEST(WasmDebugEvaluate_LinearMemory) {
  WasmRunner<int> runner(execution_tier);
  runner.builder().AddMemoryElems<int32_t>(64);

  TestCode<int> code(
      &runner,
      {WASM_STORE_MEM(MachineType::Int32(), WASM_I32V_1(32), WASM_I32V_2('A')),
       WASM_RETURN1(WASM_LOAD_MEM(MachineType::Int32(), WASM_I32V_1(32)))});

  WasmEvaluatorBuilder evaluator(execution_tier);
  // Load 4 bytes from debuggee memory at address 32, and store at the offset 33
  // of the linear memory.
  evaluator.getMemory({WASM_I32V_1(32), WASM_I32V_1(4), WASM_I32V_1(33)});
  evaluator.push_back({WASM_RETURN1(WASM_I32V_1(33)), WASM_END});

  code.BreakOnReturn(&runner);

  Isolate* isolate = runner.main_isolate();
  WasmBreakHandler BreakHandler(isolate, &evaluator);
  CHECK(!code.Run(&runner).is_null());

  WasmBreakHandler::EvaluationResult result = BreakHandler.result().ToChecked();
  CHECK(result.Error.IsNothing());
  Handle<String> rendered_value;
  CHECK(result.Result.ToHandle(&rendered_value));

  std::string utf8 =
      *v8::String::Utf8Value(reinterpret_cast<v8::Isolate*>(isolate),
                             ToApiHandle<v8::String>(rendered_value));
}

}  // namespace
}  // namespace wasm
}  // namespace internal
}  // namespace v8
