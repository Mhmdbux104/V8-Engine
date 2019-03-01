// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_FEATURES_H_
#define V8_WASM_WASM_FEATURES_H_

#include <bitset>

// The feature flags are declared in their own header.
#include "src/base/macros.h"
#include "src/wasm/wasm-feature-flags.h"

// All features, including features that do not have flags.
#define FOREACH_WASM_FEATURE FOREACH_WASM_FEATURE_FLAG

namespace v8 {
namespace internal {
class Isolate;
namespace wasm {

#define COMMA ,
#define SPACE
#define JUST_TRUE(...) true
#define DECL_ENUM(feat, ...) k##feat
#define DECL_PARAM(feat, ...) bool p##feat
#define DECL_ACCESSORS(feat, ...)            \
  bool feat() const { return get(k##feat); } \
  void set_##feat() { set(k##feat); }
#define DO_INIT(feat, ...) (p##feat ? (1ull << k##feat) : 0)
#define COUNT_WASM_FEATURE(...) +1

constexpr int kNumWasmFeatures =
    FOREACH_WASM_FEATURE(COUNT_WASM_FEATURE, SPACE);
static_assert(
    kNumWasmFeatures <= 8 * sizeof(unsigned long long),  // NOLINT(runtime/int)
    "unsigned long long constructor of std::bitset initializes all fields");

// Enabled or detected features.
class WasmFeatures {
 public:
  enum Feature : int8_t { FOREACH_WASM_FEATURE(DECL_ENUM, COMMA) };

  constexpr WasmFeatures() noexcept = default;

  explicit constexpr WasmFeatures(FOREACH_WASM_FEATURE(DECL_PARAM, COMMA))
      : features_(FOREACH_WASM_FEATURE(DO_INIT, |)) {}

  bool get(Feature feat) const { return features_[feat]; }

  void set(Feature feat) { features_[feat] = true; }

  void set(Feature feat, bool value) { features_[feat] = value; }

  FOREACH_WASM_FEATURE(DECL_ACCESSORS, SPACE)

  WasmFeatures& operator|=(WasmFeatures other) {
    features_ |= other.features_;
    return *this;
  }

 private:
  std::bitset<kNumWasmFeatures> features_;
};

ASSERT_TRIVIALLY_COPYABLE(WasmFeatures);
static_assert(sizeof(WasmFeatures) <= sizeof(void*),
              "WasmFeatures can efficiently be passed by value and stored in "
              "std::atomic");

static constexpr WasmFeatures kAllWasmFeatures{
    FOREACH_WASM_FEATURE(JUST_TRUE, COMMA)};
static constexpr WasmFeatures kNoWasmFeatures{};

#undef COMMA
#undef SPACE
#undef JUST_TRUE
#undef DECL_ENUM
#undef DECL_PARAM
#undef DECL_ACCESSORS
#undef DO_INIT
#undef COUNT_WASM_FEATURE

static constexpr WasmFeatures kAsmjsWasmFeatures = kNoWasmFeatures;

V8_EXPORT_PRIVATE WasmFeatures WasmFeaturesFromFlags();

// Enables features based on both commandline flags and the isolate.
// Precondition: A valid context must be set in {isolate->context()}.
V8_EXPORT_PRIVATE WasmFeatures WasmFeaturesFromIsolate(Isolate* isolate);

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_FEATURES_H_
