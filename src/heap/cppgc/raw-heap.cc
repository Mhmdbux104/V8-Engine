// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/raw-heap.h"

#include "src/heap/cppgc/heap-arena.h"

namespace cppgc {
namespace internal {

RawHeap::RawHeap(Heap* heap) : main_heap_(heap) {
  arenas_.reserve(static_cast<size_t>(ArenaType::kFirstUserDefined));
  for (size_t i = 0; i < static_cast<size_t>(ArenaType::kLarge); ++i) {
    arenas_.push_back(std::make_unique<NormalPageArena>(this, i));
  }
  arenas_.push_back(std::make_unique<LargePageArena>(
      this, static_cast<size_t>(ArenaType::kLarge)));
}

RawHeap::~RawHeap() = default;

}  // namespace internal
}  // namespace cppgc
