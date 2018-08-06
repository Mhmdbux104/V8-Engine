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

WasmFeatures WasmFeaturesFromFlags() {
  WasmFeatures result;
#define DO_INIT(feat, desc, val) result.feat = FLAG_experimental_wasm_##feat;
  FOREACH_WASM_FEATURE(DO_INIT)
#undef DO_INIT
  return result;
}

WasmFeatures WasmFeaturesFromIsolate(Isolate* isolate) {
  return WasmFeaturesFromFlags();
}

namespace {
const WasmFeatures kAllWasmFeatures = WasmFeatures{
#define JUST_TRUE(feat, desc, val) true,
    FOREACH_WASM_FEATURE(JUST_TRUE)
#undef JUST_TRUE
};

const WasmFeatures kNoWasmFeatures = WasmFeatures{
#define JUST_FALSE(feat, desc, val) false,
    FOREACH_WASM_FEATURE(JUST_FALSE)
#undef JUST_FALSE
};
}  // namespace

const WasmFeatures* AllWasmFeatures() { return &kAllWasmFeatures; }

const WasmFeatures* WasmFeaturesForAsmjs() { return &kNoWasmFeatures; }
}  // namespace wasm
}  // namespace internal
}  // namespace v8
