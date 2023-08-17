// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_SHARED_EPHEMERONS_H_
#define V8_HEAP_SHARED_EPHEMERONS_H_

#include <unordered_set>
#include <vector>

#include "src/heap/weak-object-worklists.h"
#include "src/objects/hash-table.h"

namespace v8::internal {

// Stores ephemeron entries for discovered shared->shared ephemerons during a
// client isolate GC. The shared GC uses this during ephemeron marking to avoid
// strongifying all client Isolate ephemerons with shared-space keys.
class SharedEphemerons final {
 public:
  void Clear() {
    // Shared ephemerons are re-discovered per mark-compact collection.
    tables.clear();
    ephemerons.clear();
  }

  std::vector<EphemeronHashTable> tables;
  std::vector<Ephemeron> ephemerons;
};

}  // namespace v8::internal

#endif  // V8_HEAP_SHARED_EPHEMERONS_H_
