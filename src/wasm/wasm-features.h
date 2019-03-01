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
#define DECL_ENUM(feat, ...) k##feat
#define DECL_PARAM(feat, ...) bool p##feat
#define DECL_ACCESSORS(feat, ...)                  \
  bool feat() const { return features_[k##feat]; } \
  void set_##feat() { features_[k##feat] = true; }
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
  using ref = std::bitset<kNumWasmFeatures>::reference;
  enum Feature : int8_t { FOREACH_WASM_FEATURE(DECL_ENUM, COMMA) };

  constexpr WasmFeatures() noexcept = default;
  explicit constexpr WasmFeatures(FOREACH_WASM_FEATURE(DECL_PARAM,
                                                       COMMA)) noexcept
      : features_(FOREACH_WASM_FEATURE(DO_INIT, |)) {}

  FOREACH_WASM_FEATURE(DECL_ACCESSORS, SPACE)

  bool operator[](Feature feature) const { return features_[feature]; }
  ref operator[](Feature feature) { return features_[feature]; }

  WasmFeatures& operator|=(WasmFeatures other) { return *this = *this | other; }
  WasmFeatures operator|(WasmFeatures other) const {
    return WasmFeatures{features_ | other.features_};
  }

  bool operator==(WasmFeatures other) const {
    return features_ == other.features_;
  }
  bool operator!=(WasmFeatures other) const {
    return features_ != other.features_;
  }

  static constexpr WasmFeatures All() {
    return WasmFeatures{std::bitset<kNumWasmFeatures>{~0ull}};
  }
  static constexpr WasmFeatures None() {
    return WasmFeatures{std::bitset<kNumWasmFeatures>{~0ull}};
  }
  static constexpr WasmFeatures AsmJs() { return None(); }

 private:
  std::bitset<kNumWasmFeatures> features_;

  explicit constexpr WasmFeatures(std::bitset<kNumWasmFeatures> bits)
      : features_(bits) {}
};

ASSERT_TRIVIALLY_COPYABLE(WasmFeatures);
static_assert(sizeof(WasmFeatures) <= sizeof(void*),
              "WasmFeatures can efficiently be passed by value and stored in "
              "std::atomic");

#undef COMMA
#undef SPACE
#undef DECL_ENUM
#undef DECL_PARAM
#undef DECL_ACCESSORS
#undef DO_INIT
#undef COUNT_WASM_FEATURE

V8_EXPORT_PRIVATE WasmFeatures WasmFeaturesFromFlags();

// Enables features based on both commandline flags and the isolate.
// Precondition: A valid context must be set in {isolate->context()}.
V8_EXPORT_PRIVATE WasmFeatures WasmFeaturesFromIsolate(Isolate* isolate);

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_FEATURES_H_
