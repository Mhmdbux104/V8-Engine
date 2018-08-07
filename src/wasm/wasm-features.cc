// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-features.h"
#include "src/flags.h"
#include "src/isolate.h"

namespace v8 {
namespace internal {
namespace wasm {

void UnionFeaturesInto(WasmFeatures* dst, WasmFeatures* src) {
#define DO_UNION(feat, desc, val) dst->feat |= src->feat;
  FOREACH_WASM_FEATURE(DO_UNION)
#undef DO_UNION
}

namespace {
inline WasmFeatures WasmFeaturesFromFlags() {
  return WasmFeatures{
#define DO_FLAG_INIT(feat, desc, val) .feat = FLAG_experimental_wasm_##feat,
      FOREACH_WASM_FEATURE(DO_FLAG_INIT)
#undef DO_FLAG_INIT
  };
}
};  // namespace

WasmFeatures WasmFeaturesFromIsolate(Isolate* isolate) {
  return WasmFeaturesFromFlags();
}
}  // namespace wasm
}  // namespace internal
}  // namespace v8
