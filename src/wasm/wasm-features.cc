// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-features.h"

#include "src/execution/isolate-inl.h"
#include "src/flags/flags.h"
#include "src/handles/handles-inl.h"

namespace v8 {
namespace internal {
namespace wasm {

// static
WasmFeatures WasmFeatures::FromFlags() {
  WasmFeatures features = WasmFeatures::None();
#if DRUMBRAKE
#define FLAG_REF(feat, ...)                                        \
  if (!v8_flags.wasm_jitless && v8_flags.experimental_wasm_##feat) \
    features.Add(kFeature_##feat);
#else  // DRUMBRAKE
#define FLAG_REF(feat, ...) \
  if (v8_flags.experimental_wasm_##feat) features.Add(kFeature_##feat);
#endif  // DRUMBRAKE
  FOREACH_WASM_FEATURE_FLAG(FLAG_REF)
#undef FLAG_REF
#define NON_FLAG_REF(feat, ...) features.Add(kFeature_##feat);
  FOREACH_WASM_NON_FLAG_FEATURE(NON_FLAG_REF)
#undef NON_FLAG_REF

#if DRUMBRAKE
  // These experimental features are supported by DrumBrake.
  if (v8_flags.experimental_wasm_return_call) {
    features.Add(kFeature_return_call);
  }
  if (v8_flags.experimental_wasm_extended_const) {
    features.Add(kFeature_extended_const);
  }
  if (v8_flags.experimental_wasm_relaxed_simd) {
    features.Add(kFeature_relaxed_simd);
  }
  if (v8_flags.experimental_wasm_gc) {
    features.Add(kFeature_gc);
  }
  if (v8_flags.experimental_wasm_typed_funcref) {
    features.Add(kFeature_typed_funcref);
  }
#endif  // DRUMBRAKE

  return features;
}

// static
WasmFeatures WasmFeatures::FromIsolate(Isolate* isolate) {
  return FromContext(isolate, isolate->native_context());
}

// static
WasmFeatures WasmFeatures::FromContext(Isolate* isolate,
                                       Handle<NativeContext> context) {
  WasmFeatures features = WasmFeatures::FromFlags();

#if DRUMBRAKE
  if (!v8_flags.wasm_jitless) {
#endif  // DRUMBRAKE
    if (isolate->IsWasmGCEnabled(context)) {
      features.Add(kFeature_gc);
      // Also enable typed function references, since the commandline flag
      // implication won't do that for us in this case.
      features.Add(kFeature_typed_funcref);
    }
    if (isolate->IsWasmStringRefEnabled(context)) {
      features.Add(kFeature_stringref);
    }
    if (isolate->IsWasmInliningEnabled(context)) {
      features.Add(kFeature_inlining);
    }
    if (isolate->IsWasmImportedStringsEnabled(context)) {
      features.Add(kFeature_imported_strings);
    }
#if DRUMBRAKE
  }
#endif  // DRUMBRAKE
  // This space intentionally left blank for future Wasm origin trials.
  return features;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
