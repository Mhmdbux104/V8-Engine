// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// The feature flags are declared in their own header.
#include "src/wasm/wasm-feature-flags.h"

#ifndef V8_WASM_WASM_FEATURES_H_
#define V8_WASM_WASM_FEATURES_H_

// All features, including features that do not have flags.
#define FOREACH_WASM_FEATURE(V) FOREACH_WASM_FEATURE_FLAG(V)

namespace v8 {
namespace internal {
class Isolate;
namespace wasm {

// Enabled or detected features.
struct WasmFeatures {
#define DECL_FIELD(feat, desc, val) bool feat = false;
  FOREACH_WASM_FEATURE(DECL_FIELD)
#undef DECL_FIELD
};

const WasmFeatures* AllWasmFeatures();
const WasmFeatures* WasmFeaturesForAsmjs();
WasmFeatures WasmFeaturesFromFlags();
WasmFeatures WasmFeaturesFromIsolate(Isolate* isolate);
void UnionFeaturesInto(WasmFeatures* dst, WasmFeatures* src);

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_FEATURES_H_
