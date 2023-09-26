// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/linear-allocation-area.h"

#include "src/base/iterator.h"
#include "src/base/platform/mutex.h"

namespace v8 {
namespace internal {

LabOriginalLimits::LabOriginalLimits() {
  Node* prev = nullptr;
  for (auto& heap_data : base::Reversed(labs_)) {
    heap_data.next_free = prev;
    prev = &heap_data;
  }
  freelist_head_ = prev;
}

LabOriginalLimits::LabHandle LabOriginalLimits::AllocateLabHandle() {
  base::SharedMutexGuard<base::MutexSharedType::kExclusive> lock(&mutex_);

  CHECK_WITH_MSG(freelist_head_,
                 "Ran out of LAB entries. Too many local heaps?");

  // Allocate from the free-list.
  auto* new_limits = freelist_head_;
  freelist_head_ = freelist_head_->next_free;

  DCHECK(!new_limits->prev_allocated);
  DCHECK(!new_limits->next_allocated);

  // Link into the allocated-list head.
  if (allocated_list_head_) {
    allocated_list_head_->prev_allocated = new_limits;
  }
  new_limits->next_allocated = allocated_list_head_;
  allocated_list_head_ = new_limits;

  return LabHandle{*this, *new_limits};
}

LabOriginalLimits::PendingObjectHandle
LabOriginalLimits::AllocateObjectHandle() {
  base::SharedMutexGuard<base::MutexSharedType::kExclusive> lock(&mutex_);

  CHECK_WITH_MSG(freelist_head_,
                 "Ran out of LAB entries. Too many local heaps?");

  // Allocate from the free-list.
  auto* new_limits = freelist_head_;
  freelist_head_ = freelist_head_->next_free;

  DCHECK(!new_limits->prev_allocated);
  DCHECK(!new_limits->next_allocated);

  // Link into the allocated-list head.
  if (allocated_list_head_) {
    allocated_list_head_->prev_allocated = new_limits;
  }
  new_limits->next_allocated = allocated_list_head_;
  allocated_list_head_ = new_limits;

  return PendingObjectHandle{*this, *new_limits};
}

void LabOriginalLimits::FreeNode(LabOriginalLimits::Node& lab) {
  base::SharedMutexGuard<base::MutexSharedType::kExclusive> lock(&mutex_);

  // Move into the free-list.
  lab.next_free = freelist_head_;
  freelist_head_ = &lab;

  // Unlink from the allocated-list.
  if (lab.prev_allocated) {
    lab.prev_allocated->next_allocated = lab.next_allocated;
  } else {
    DCHECK_EQ(allocated_list_head_, &lab);
    allocated_list_head_ = lab.next_allocated;
  }
  if (lab.next_allocated) {
    lab.next_allocated->prev_allocated = lab.prev_allocated;
  }

  lab.prev_allocated = nullptr;
  lab.next_allocated = nullptr;

  BumpVersion();
}

LabOriginalLimits::Snapshot LabOriginalLimits::CreateEmptySnapshot() {
  return {};
}

bool LabOriginalLimits::UpdateSnapshotIfNeeded(Snapshot& snapshot) {
  auto current_version = version_.load(std::memory_order_acquire);
  if (current_version == snapshot.version_) return false;

  snapshot.labs_.clear();
  snapshot.objects_.clear();

  base::SharedMutexGuard<base::MutexSharedType::kShared> lock(&mutex_);
  for (auto* allocated_lab = allocated_list_head_; allocated_lab;
       allocated_lab = allocated_lab->next_allocated) {
    // Don't take a snapshot of empty labs.
    if (!allocated_lab->lab.top) {
      DCHECK(!allocated_lab->lab.limit);
      continue;
    }
    if (allocated_lab->lab.top == allocated_lab->lab.limit) {
      snapshot.objects_.emplace_back(allocated_lab->lab.top);
    } else {
      snapshot.labs_.emplace_back(
          Lab{allocated_lab->lab.top, allocated_lab->lab.limit});
    }
  }

  snapshot.version_ = current_version;
  return true;
}

void LabOriginalLimits::UpdateLabLimits(Node& node, Address top,
                                        Address limit) {
  base::SharedMutexGuard<base::MutexSharedType::kExclusive> lock(&mutex_);
  node.lab.top = top;
  node.lab.limit = limit;
  BumpVersion();
}

LabOriginalLimits::LabHandle::~LabHandle() { limits_.FreeNode(node_); }

void LabOriginalLimits::LabHandle::UpdateLimits(Address top, Address limit) {
  limits_.UpdateLabLimits(node_, top, limit);
}

LabOriginalLimits::PendingObjectHandle::~PendingObjectHandle() {
  limits_.FreeNode(node_);
}

void LabOriginalLimits::PendingObjectHandle::UpdateAddress(Address base) {
  reset_ = false;
  limits_.UpdateLabLimits(node_, base, base);
}

void LabOriginalLimits::PendingObjectHandle::Reset() {
  if (reset_) return;
  limits_.UpdateLabLimits(node_, kNullAddress, kNullAddress);
  reset_ = true;
}

}  // namespace internal
}  // namespace v8
