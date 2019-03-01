// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-features.h"
#include "src/flags.h"
#include "src/handles-inl.h"
#include "src/isolate.h"

namespace v8 {
namespace internal {
namespace wasm {

#define COMMA ,
#define FLAG_REF(feat, desc, val) FLAG_experimental_wasm_##feat

WasmFeatures WasmFeaturesFromFlags() {
  return WasmFeatures{FOREACH_WASM_FEATURE(FLAG_REF, COMMA)};
}

WasmFeatures WasmFeaturesFromIsolate(Isolate* isolate) {
  WasmFeatures features = WasmFeaturesFromFlags();
  if (isolate->AreWasmThreadsEnabled(handle(isolate->context(), isolate))) {
    features.set_threads();
  }
  return features;
}

#undef FLAG_REF
#undef COMMA

}  // namespace wasm
}  // namespace internal
}  // namespace v8
