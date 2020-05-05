// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/testing.h"

#include "src/heap/cppgc/heap.h"

namespace cppgc {
namespace internal {
namespace {

Heap::GCConfig::StackState GetStackState(
    cppgc::testing::Heap::StackState stack_state) {
  switch (stack_state) {
    case cppgc::testing::Heap::StackState::kEmpty:
      return Heap::GCConfig::StackState::kEmpty;
    case cppgc::testing::Heap::StackState::kNonEmpty:
      return Heap::GCConfig::StackState::kNonEmpty;
  }
}

}  // namespace
}  // namespace internal

namespace testing {

Heap::Heap(std::shared_ptr<cppgc::Heap> heap) : heap_(std::move(heap)) {}

void Heap::CollectGarbage(StackState stack_state) {
  internal::Heap::From(heap_.get())
      ->CollectGarbage(
          internal::Heap::GCConfig{internal::GetStackState(stack_state)});
}

}  // namespace testing
}  // namespace cppgc
