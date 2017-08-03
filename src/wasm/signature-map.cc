// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/signature-map.h"

namespace v8 {
namespace internal {
namespace wasm {

void SignatureMap::Init(const std::vector<FunctionSig*>& signatures) {
  if (signatures.empty()) return;
  std::vector<FunctionSig*> ordered(signatures);
  CompareFunctionSigs comparer;
  std::sort(ordered.begin(), ordered.end(), comparer);
  size_t bucket = 0;
  buckets_.push_back(ordered[bucket]);
  for (size_t i = 1; i < ordered.size(); ++i) {
    if (!ordered[bucket]->Equals(ordered[i])) {
      bucket = i;
      buckets_.push_back(ordered[bucket]);
    }
  }
  initialized_ = true;
}

int32_t SignatureMap::Find(FunctionSig* sig) const {
  if (buckets_.empty()) return -1;
  size_t lo = 0;
  size_t hi = buckets_.size() - 1;
  SignatureMap::CompareFunctionSigs comparer;
  if (comparer(sig, buckets_[lo]) || comparer(buckets_[hi], sig)) return -1;

  while (lo < hi) {
    size_t half = lo + (hi - lo) / 2;
    if (buckets_[half]->Equals(sig)) return static_cast<int>(half);
    if (comparer(sig, buckets_[half]))
      hi = half - 1;
    else
      lo = half + 1;
  }
  DCHECK_EQ(lo, hi);
  if (buckets_[lo]->Equals(sig)) return static_cast<int>(lo);
  return -1;
}

bool SignatureMap::CompareFunctionSigs::operator()(FunctionSig* a,
                                                   FunctionSig* b) const {
  if (a == b) return false;
  if (a->return_count() < b->return_count()) return true;
  if (a->return_count() > b->return_count()) return false;
  if (a->parameter_count() < b->parameter_count()) return true;
  if (a->parameter_count() > b->parameter_count()) return false;
  for (size_t r = 0; r < a->return_count(); r++) {
    if (a->GetReturn(r) < b->GetReturn(r)) return true;
    if (a->GetReturn(r) > b->GetReturn(r)) return false;
  }
  for (size_t p = 0; p < a->parameter_count(); p++) {
    if (a->GetParam(p) < b->GetParam(p)) return true;
    if (a->GetParam(p) > b->GetParam(p)) return false;
  }
  return false;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
