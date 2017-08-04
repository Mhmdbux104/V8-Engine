// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/signature-map.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {
typedef std::pair<int, FunctionSig*> IdentifiedSig;

struct CompareFunctionSigs {
  bool operator()(FunctionSig* a, FunctionSig* b) const {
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
};

struct CompareIdentifiedSigs {
  bool operator()(const IdentifiedSig& sig_a,
                  const IdentifiedSig& sig_b) const {
    return sig_comparer(sig_a.second, sig_b.second);
  }
  CompareFunctionSigs sig_comparer;
};
}  // namespace

void SignatureMap::Init(const std::vector<FunctionSig*>& signatures) {
  if (signatures.empty()) return;
  std::vector<IdentifiedSig> ordered(signatures.size());
  for (uint32_t i = 0, e = static_cast<uint32_t>(signatures.size()); i < e;
       ++i) {
    ordered[i] = std::make_pair(i, signatures[i]);
  }
  CompareIdentifiedSigs comparer;
  std::sort(ordered.begin(), ordered.end(), comparer);
  id_cache_.resize(signatures.size());
  uint32_t bucket = 0;
  buckets_.push_back(ordered[bucket].second);
  id_cache_[ordered[0].first] = 0;
  for (uint32_t i = 1, e = static_cast<uint32_t>(ordered.size()); i < e; ++i) {
    if (!ordered[bucket].second->Equals(ordered[i].second)) {
      bucket = i;
      buckets_.push_back(ordered[bucket].second);
    }
    id_cache_[ordered[i].first] = static_cast<uint32_t>(buckets_.size() - 1);
  }
  initialized_ = true;
}

uint32_t SignatureMap::Find(uint32_t sig_id) const { return id_cache_[sig_id]; }

int32_t SignatureMap::Find(FunctionSig* sig) const {
  if (buckets_.empty()) return -1;
  size_t lo = 0;
  size_t hi = buckets_.size() - 1;
  CompareFunctionSigs comparer;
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

}  // namespace wasm
}  // namespace internal
}  // namespace v8
