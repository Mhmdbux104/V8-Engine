// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#include "include/libplatform/libplatform.h"
#include "include/v8-context.h"
#include "include/v8-exception.h"
#include "include/v8-isolate.h"
#include "include/v8-local-handle.h"
#include "src/base/vector.h"
#include "src/execution/isolate-inl.h"
#include "src/heap/factory.h"
#include "src/objects/objects-inl.h"
#include "src/wasm/fuzzing/random-module-generation.h"
#include "src/wasm/interpreter/wasm-interpreter.h"
#include "src/wasm/module-decoder.h"
#include "src/wasm/wasm-engine.h"
#include "src/wasm/wasm-feature-flags.h"
#include "src/wasm/wasm-module-builder.h"
#include "src/wasm/wasm-module.h"
#include "src/zone/zone.h"
#include "test/common/wasm/flag-utils.h"
#include "test/common/wasm/wasm-module-runner.h"
#include "test/fuzzer/fuzzer-support.h"
#include "test/fuzzer/wasm/fuzzer-common.h"
#include "test/fuzzer/wasm/interpreter/interpreter-fuzzer-common.h"
#include "test/fuzzer/wasm/interpreter/wasm-fast-interpreter-module-runner.h"

#ifndef V8_ENABLE_DRUMBRAKE
#define V8_ENABLE_DRUMBRAKE true
#else
#undef V8_ENABLE_DRUMBRAKE
#define V8_ENABLE_DRUMBRAKE true
#endif
namespace i = v8::internal;
namespace fuzzing = v8::internal::wasm::fuzzing;

std::mt19937_64 MersenneTwister(const char* data, size_t size) {
  std::mt19937_64 rng;
  std::string str = std::string(data, size);
  std::size_t hash = std::hash<std::string>()(str);
  rng.seed(hash);
  return rng;
}

bool GenerateModule(i::Isolate* isolate, i::Zone* zone,
                    v8::base::Vector<const uint8_t> data,
                    i::wasm::ZoneBuffer* buffer) {
  v8::internal::wasm::ValueType kIntTypes4[4];
  v8::internal::wasm::FunctionSig sig_i_iii{1, 3, kIntTypes4};
  v8::internal::wasm::WasmModuleBuilder builder(zone);
  v8::internal::wasm::WasmFunctionBuilder* f = builder.AddFunction(&sig_i_iii);
  f->EmitCode(data.begin(), static_cast<uint32_t>(data.size()));
  uint8_t end_opcode = v8::internal::wasm::kExprEnd;
  f->EmitCode(&end_opcode, 1);
  builder.AddExport(v8::base::CStrVector("main"), f);

  builder.AddMemory(0, 32);
  builder.WriteTo(buffer);
  return true;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  auto rnd_gen = MersenneTwister(reinterpret_cast<const char*>(data), size);

  i::wasm::fuzzer::InitializeDrumbrakeForFuzzing();

  v8_fuzzer::FuzzerSupport* support = v8_fuzzer::FuzzerSupport::Get();
  v8::Isolate* isolate = support->GetIsolate();

  i::Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);

  // Clear any pending exceptions from a prior run.
  if (i_isolate->has_exception()) {
    i_isolate->clear_exception();
  }

  v8::Isolate::Scope isolate_scope(isolate);
  v8::HandleScope handle_scope(isolate);
  v8::Context::Scope context_scope(support->GetContext());

  // Drumbrake may not support some experimental features yet.
  // i::wasm::fuzzer::EnableExperimentalWasmFeatures(isolate);

  v8::TryCatch try_catch(isolate);
  i::wasm::testing::SetupIsolateForWasmModule(i_isolate);

  i::AccountingAllocator allocator;
  i::Zone zone(&allocator, ZONE_NAME);
  i::wasm::ZoneBuffer buffer(&zone);

  if (!GenerateModule(i_isolate, &zone, {data, size}, &buffer)) {
    return 0;
  }

  i::wasm::ModuleWireBytes wire_bytes(buffer.begin(), buffer.end());

  i::HandleScope scope(i_isolate);
  i::wasm::ErrorThrower thrower(i_isolate, "wasm fuzzer");
  i::DirectHandle<i::WasmModuleObject> module_object;
  auto enabled_features = i::wasm::WasmEnabledFeatures::FromIsolate(i_isolate);
  bool compiles = i::wasm::GetWasmEngine()
                      ->SyncCompile(i_isolate, enabled_features,
                                    fuzzing::CompileTimeImportsForFuzzing(),
                                    &thrower, v8::base::OwnedCopyOf(buffer))
                      .ToHandle(&module_object);
  // todo: add similar GenerateTestCase code for wasm fast interpreter
  // if (i::v8_flags.wasm_fuzzer_gen_test) {
  //   i::wasm::fuzzer::GenerateTestCase(i_isolate, wire_bytes, compiles);
  // }
  if (compiles) {
    i::wasm::fuzzer::FastInterpretAndExecuteModule(i_isolate, module_object,
                                                   rnd_gen);
  }
  thrower.Reset();

  // Pump the message loop and run micro tasks, e.g. GC finalization tasks.
  support->PumpMessageLoop(v8::platform::MessageLoopBehavior::kDoNotWait);
  isolate->PerformMicrotaskCheckpoint();
  return 0;
}
