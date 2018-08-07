// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_FEATURES_H_
#define V8_WASM_WASM_FEATURES_H_

// The feature flags are declared in their own header.
#include "src/base/macros.h"
#include "src/wasm/wasm-feature-flags.h"

// All features, including features that do not have flags.
#define FOREACH_WASM_FEATURE(V) FOREACH_WASM_FEATURE_FLAG(V)

namespace v8 {
namespace internal {
class Isolate;
namespace wasm {

struct MyBools {
  bool a = false;
  bool b = false;
};

static constexpr MyBools kMyBools1 = {false, false};

static constexpr MyBools kMyBools2 = {
    false, false,
};

static constexpr MyBools kMyBools3 = {.a = false, .b = false};

static constexpr MyBools kMyBools4 = {
    .a = false, .b = false,
};

static constexpr MyBools kMyBools5{.a = false, .b = false};

static constexpr MyBools kMyBools6{
    .a = false, .b = false,
};

//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--
//--

// Enabled or detected features.
struct WasmFeatures {
#define DECL_FIELD(feat, desc, val) bool feat = false;
  FOREACH_WASM_FEATURE(DECL_FIELD)
#undef DECL_FIELD
};

static constexpr WasmFeatures kAllWasmFeatures = {
#define JUST_TRUE(feat, desc, val) .feat = true,
    FOREACH_WASM_FEATURE(JUST_TRUE)
#undef JUST_TRUE
};

static constexpr WasmFeatures kNoWasmFeatures = {
#define JUST_FALSE(feat, desc, val) .feat = false,
    FOREACH_WASM_FEATURE(JUST_FALSE)
#undef JUST_FALSE
};

static constexpr WasmFeatures kAsmjsWasmFeatures = kNoWasmFeatures;

V8_EXPORT_PRIVATE WasmFeatures WasmFeaturesFromIsolate(Isolate* isolate);
V8_EXPORT_PRIVATE void UnionFeaturesInto(WasmFeatures* dst, WasmFeatures* src);

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_FEATURES_H_
