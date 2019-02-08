// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HASH_SEED_INL_H_
#define V8_HASH_SEED_INL_H_

#include <stdint.h>

// TODO(jkummerow): Get rid of this by breaking circular include dependencies.
namespace v8 {
namespace internal {

class Isolate;

inline uint64_t HashSeed(Isolate* isolate);

}  // namespace internal
}  // namespace v8

#include "src/objects/fixed-array-inl.h"
#include "src/roots-inl.h"

namespace v8 {
namespace internal {

inline uint64_t HashSeed(Isolate* isolate) {
  uint64_t seed;
  ReadOnlyRoots(isolate).hash_seed()->copy_out(
      0, reinterpret_cast<byte*>(&seed), kInt64Size);
  DCHECK(FLAG_randomize_hashes || seed == 0);
  return seed;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_HASH_SEED_INL_H_
