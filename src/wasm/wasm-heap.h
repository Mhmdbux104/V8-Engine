// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_HEAP_H_
#define V8_WASM_HEAP_H_

#include <list>

#include "src/objects.h"
#include "src/vector.h"

namespace v8 {
namespace internal {
namespace wasm {

// Sorted, disjoint and non-overlapping memory ranges. A range is of the
// form [start, end). So there's no [start, end), [end, other_end),
// because that should have been reduced to [start, other_end).
using Range = std::pair<Address, Address>;
class DisjointMemory {
 public:
  enum ExtractionMode : bool { kAny = false, kContiguous = true };
  DisjointMemory() {}
  explicit DisjointMemory(Address, Address);
  DisjointMemory(const DisjointMemory&) = delete;
  DisjointMemory& operator=(const DisjointMemory&) = delete;

  DisjointMemory(DisjointMemory&& other) = default;
  DisjointMemory& operator=(DisjointMemory&& other) = default;

  void Merge(DisjointMemory&&);
  DisjointMemory Extract(size_t size, ExtractionMode mode = kAny);
  bool IsEmpty() const { return ranges_.empty(); }
  std::list<Range> ranges() const { return ranges_; }

 private:
  std::list<Range> ranges_;
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8
#endif
