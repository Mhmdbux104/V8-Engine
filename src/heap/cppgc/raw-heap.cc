// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/raw-heap.h"

#include "src/heap/cppgc/heap-space.h"

namespace cppgc {
namespace internal {

RawHeap::RawHeap(Heap* heap) : main_heap_(heap) {
  spaces_.reserve(static_cast<size_t>(SpaceType::kFirstUserDefined));
  for (size_t i = 0; i < static_cast<size_t>(SpaceType::kLarge); ++i) {
    spaces_.push_back(std::make_unique<NormalPageSpace>(this, i));
  }
  spaces_.push_back(std::make_unique<LargePageSpace>(
      this, static_cast<size_t>(SpaceType::kLarge)));
}

RawHeap::~RawHeap() = default;

}  // namespace internal
}  // namespace cppgc
