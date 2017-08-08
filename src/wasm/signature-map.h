// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_SIGNATURE_MAP_H_
#define V8_WASM_SIGNATURE_MAP_H_

#include "src/signature.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {
namespace wasm {

// A signature map canonicalizes signatures into a range of indices so that
// two different {FunctionSig} instances with the same contents map to the
// same index.
class V8_EXPORT_PRIVATE SignatureMap {
 public:
  // Allow default construction and move construction (because we have vectors
  // of objects containing SignatureMaps), but disallow copy or assign. It's
  // too easy to get security bugs by accidentally updating a copy of the map.
  SignatureMap() = default;
  SignatureMap(SignatureMap&&) = default;
  void Init(const std::vector<FunctionSig*>& signatures);
  // Gets the index for a signature, returning {-1} if not found.
  int32_t Find(FunctionSig* sig) const;
  uint32_t Find(uint32_t sig_id) const;
  bool IsInitialized() const { return initialized_; }
  size_t Size() const { return buckets_.size(); }
  FunctionSig* GetCanonical(uint32_t canonical_id) const {
    return buckets_[canonical_id];
  }

 private:
  bool initialized_ = false;
  std::vector<FunctionSig*> buckets_;
  std::vector<uint32_t> id_cache_;
  DISALLOW_COPY_AND_ASSIGN(SignatureMap);
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_SIGNATURE_MAP_H_
