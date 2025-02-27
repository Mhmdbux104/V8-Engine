// Copyright 2016 the V8 project authors. All rights reserved.
// Copyright (C) Microsoft Corporation. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/common/wasm/wasm-fast-interpreter-module-runner.h"

#include <cstdlib>
#include <limits>
#include <random>

#include "src/execution/isolate.h"
#include "src/handles/handles.h"
#include "src/objects/heap-number-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/property-descriptor.h"
#include "src/trap-handler/trap-handler.h"
#include "src/wasm/interpreter/wasm-interpreter-runtime.h"
#include "src/wasm/interpreter/wasm-interpreter.h"
#include "src/wasm/module-decoder.h"
#include "src/wasm/wasm-engine.h"
#include "src/wasm/wasm-js.h"
#include "src/wasm/wasm-module.h"
#include "src/wasm/wasm-objects.h"
#include "src/wasm/wasm-opcodes.h"
#include "src/wasm/wasm-result.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace testing {

std::vector<WasmValue> FastMakeDefaultInterpreterArguments(
    Isolate* isolate, const FunctionSig* sig, std::mt19937_64 mt_generator_64) {
  size_t param_count = sig->parameter_count();
  std::vector<WasmValue> arguments(param_count);
  int64_t rand_num = 0;

  for (size_t i = 0; i < param_count; ++i) {
    rand_num = mt_generator_64();
    switch (sig->GetParam(i).kind()) {
      case kI32:
        arguments[i] = WasmValue(static_cast<int32_t>(rand_num));
        break;
      case kI64:
        arguments[i] = WasmValue(rand_num);
        break;
      case kF32:
        arguments[i] = WasmValue(static_cast<float>(rand_num));
        break;
      case kF64:
        arguments[i] = WasmValue(static_cast<double>(rand_num));
        break;
      case kRefNull:
        if (sig->GetParam(i).heap_representation() == HeapType::kExtern) {
          arguments[i] = WasmValue(
              Cast<Object>(isolate->factory()->NewHeapNumber(rand_num + 0.125)),
              CanonicalValueType::RefNull(
                  sig->GetParam(i).heap_representation()));
        } else {
          arguments[i] = WasmValue(isolate->factory()->null_value(),
                                   CanonicalValueType::RefNull(
                                       sig->GetParam(i).heap_representation()));
        }
        break;
      case kS128: {
        int64_t rand_num2 = mt_generator_64();
        const int64_t simd_value[2] = {rand_num, rand_num2};
        arguments[i] = WasmValue(reinterpret_cast<const uint8_t*>(simd_value),
                                 (CanonicalValueType)sig->GetParam(i));
        break;
      }
      case kRef:
      case kI8:
      case kI16:
      case kF16:
      case kVoid:
      case kTop:
      case kBottom:
        UNREACHABLE();
    }
  }

  return arguments;
}

WasmInterpretationResult FastInterpretWasmModule(
    Isolate* isolate, DirectHandle<WasmInstanceObject> instance,
    int32_t function_index, const std::vector<WasmValue>& args,
    std::vector<WasmValue>& rets) {
  Zone zone(isolate->allocator(), ZONE_NAME);
  v8::internal::HandleScope scope(isolate);
  const WasmFunction* func = &instance->module()->functions[function_index];

  CHECK(func->exported);
  // This would normally be handled by export wrappers.
  if (!IsJSCompatibleSignature(
          reinterpret_cast<const wasm::CanonicalSig*>(func->sig))) {
    return WasmInterpretationResult::Trapped(false);
  }

  if (v8_flags.wasm_jitless) {
    isolate->clear_exception();

    wasm::WasmInterpreterThread* thread =
        wasm::WasmInterpreterThread::GetCurrentInterpreterThread(isolate);

    DirectHandle<Tuple2> interpreter_object =
        v8::internal::WasmTrustedInstanceData::GetOrCreateInterpreterObject(
            instance);

    int* thread_in_wasm_code =
        trap_handler::GetThreadInWasmThreadLocalAddress();
    *thread_in_wasm_code = true;
    // Assume an instance can run in only one thread.
    wasm::InterpreterHandle* handle =
        wasm::GetOrCreateInterpreterHandle(isolate, interpreter_object);

    bool success = handle->wasm::InterpreterHandle::Execute(
        thread, 0, static_cast<uint32_t>(function_index), args, rets);
    *thread_in_wasm_code = false;

    // Returned values should not be the hole value.
    if (success) {
      for (auto& wasm_value : rets) {
        if (wasm_value.type().is_reference())
          CHECK(!IsTheHole(*wasm_value.to_ref()));
      }
    }

    return success ? WasmInterpretationResult::Finished(0, false)
                   : WasmInterpretationResult::Failed();
  } else {
    // shouldn't get here
    return WasmInterpretationResult::Failed();
  }
}

}  // namespace testing
}  // namespace wasm
}  // namespace internal
}  // namespace v8
