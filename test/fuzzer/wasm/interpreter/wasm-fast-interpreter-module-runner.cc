// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/fuzzer/wasm/interpreter/wasm-fast-interpreter-module-runner.h"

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

    for (const WasmValue& arg : args) {
      if (arg.type().is_reference()) {
        // We should pass WasmNull as null argument, not a JS null value.
        CHECK(!IsNull(*arg.to_ref(), isolate));
      }
    }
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
