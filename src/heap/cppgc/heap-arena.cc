// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/heap-arena.h"

#include <algorithm>

#include "src/base/logging.h"
#include "src/heap/cppgc/raw-heap.h"

namespace cppgc {
namespace internal {

BaseArena::BaseArena(RawHeap* heap, size_t index, bool is_large)
    : heap_(heap), index_(index), is_large_(is_large) {}

void BaseArena::AddPage(BasePage* page) {
  DCHECK_EQ(pages_.cend(), std::find(pages_.cbegin(), pages_.cend(), page));
  pages_.push_back(page);
}

void BaseArena::RemovePage(BasePage* page) {
  auto it = std::find(pages_.cbegin(), pages_.cend(), page);
  DCHECK_NE(pages_.cend(), it);
  pages_.erase(it);
}

BaseArena::Pages BaseArena::ExtractPages() {
  BaseArena::Pages detached = std::move(pages_);
  // pages_ are still in valid, but unspecified state. Clear them explicitly.
  pages_.clear();
  return detached;
}

NormalPageArena::NormalPageArena(RawHeap* heap, size_t index)
    : BaseArena(heap, index, /*is_large*/ false) {}

void NormalPageArena::ResetLinearAllocation() {
  if (current_lab_.Size()) {
    free_list_.Add({current_lab_.Start(), current_lab_.Size()});
    current_lab_.Set(nullptr, 0);
  }
}

LargePageArena::LargePageArena(RawHeap* heap, size_t index)
    : BaseArena(heap, index, /*is_large*/ true) {}

}  // namespace internal
}  // namespace cppgc
