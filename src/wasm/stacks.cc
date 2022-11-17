// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/stacks.h"

#include "src/base/platform/platform.h"

namespace v8::internal::wasm {

// static
StackMemory* StackMemory::GetCurrentStackView(Isolate* isolate) {
  uintptr_t limit = isolate->stack_guard()->real_jslimit();
  uintptr_t stack_start = base::Stack::GetStackStart();
  DCHECK_LE(limit, stack_start);
  size_t size = stack_start - limit;
  return new StackMemory(isolate, reinterpret_cast<byte*>(limit), size);
}

StackMemory::~StackMemory() {
  if (v8_flags.trace_wasm_stack_switching) {
    PrintF("Delete stack #%d\n", id_);
  }
  if (first_segment_) delete first_segment_;
  // We don't need to handle removing the last stack from the list (next_ ==
  // this). This only happens on isolate tear down, otherwise there is always
  // at least one reachable stack (the active stack).
  isolate_->wasm_stacks() = next_;
  prev_->next_ = next_;
  next_->prev_ = prev_;
}

StackMemory::StackSegment::StackSegment(size_t size) {
  PageAllocator* allocator = GetPlatformPageAllocator();
  size_ = size;
  size_ = RoundUp(size_, allocator->AllocatePageSize());
  limit_ = static_cast<byte*>(
      allocator->AllocatePages(nullptr, size_, allocator->AllocatePageSize(),
                               PageAllocator::kReadWrite));
}

StackMemory::StackSegment::~StackSegment() {
  PageAllocator* allocator = GetPlatformPageAllocator();
  allocator->DecommitPages(limit_, size_);
  if (next_segment_) delete next_segment_;
}

void StackMemory::Add(StackMemory* stack) {
  stack->next_ = this->next_;
  stack->prev_ = this;
  this->next_->prev_ = stack;
  this->next_ = stack;
}

bool StackMemory::Grow() {
  DCHECK(owned_);
  if (active_segment_->next_segment_ != nullptr) {
    active_segment_ = active_segment_->next_segment_;
  } else {
    const size_t size_limit = v8_flags.stack_size * KB;
    size_t room_to_grow = size_limit - std::min(used_size(), size_limit);
    size_t new_size = std::min(2 * active_segment_->size_, room_to_grow);
    if (new_size < 4 * KB) {
      // we cannot grow less than page size
      if (v8_flags.trace_wasm_stack_switching) {
        PrintF("Stack #%d reached the grow limit %d bytes\n", id_,
               static_cast<int>(size_limit));
      }
      return false;
    }
    auto new_segment = new StackSegment(new_size);
    new_segment->prev_segment_ = active_segment_;
    active_segment_->next_segment_ = new_segment;
    active_segment_ = new_segment;
  }
  if (v8_flags.trace_wasm_stack_switching) {
    PrintF("Grow stack #%d by %d bytes (limit: %p, base: %p)\n", id_,
           static_cast<int>(active_segment_->size_), active_segment_->limit_,
           active_segment_->limit_ + active_segment_->size_);
  }
  return true;
}

void StackMemory::Shrink() {
  DCHECK(owned_);
  DCHECK_NE(active_segment_->prev_segment_, nullptr);
  active_segment_ = active_segment_->prev_segment_;
  if (v8_flags.trace_wasm_stack_switching) {
    PrintF("Shrink stack #%d (limit: %p, base: %p)\n", id_,
           active_segment_->limit_,
           active_segment_->limit_ + active_segment_->size_);
  }
}

StackMemory::StackMemory(Isolate* isolate) : isolate_(isolate), owned_(true) {
  static std::atomic<int> next_id(1);
  id_ = next_id.fetch_add(1);
  size_t kJsStackSizeKB = v8_flags.wasm_stack_switching_stack_size;
  first_segment_ = new StackSegment((kJsStackSizeKB + kJSLimitOffsetKB) * KB);
  active_segment_ = first_segment_;
  size_ = first_segment_->size_;
  limit_ = first_segment_->limit_;
  if (v8_flags.trace_wasm_stack_switching) {
    PrintF("Allocate stack #%d (limit: %p, base: %p)\n", id_, limit_,
           limit_ + size_);
  }
}

// Overload to represent a view of the libc stack.
StackMemory::StackMemory(Isolate* isolate, byte* limit, size_t size)
    : isolate_(isolate), limit_(limit), size_(size), owned_(false) {
  id_ = 0;
}

}  // namespace v8::internal::wasm
