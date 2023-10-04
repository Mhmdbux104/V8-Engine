// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/linear-allocation-area.h"

#include "src/base/iterator.h"
#include "src/base/platform/mutex.h"

namespace v8 {
namespace internal {

LabOriginalLimits::LabHandle LabOriginalLimits::AllocateLabHandle() {
  return LabHandle{*this, AllocateNode()};
}

LabOriginalLimits::PendingObjectHandle
LabOriginalLimits::AllocateObjectHandle() {
  return PendingObjectHandle{*this, AllocateNode()};
}

size_t LabOriginalLimits::AllocateNode() {
  base::SharedMutexGuard<base::MutexSharedType::kExclusive> lock(&mutex_);

  nodes_.emplace_back();
  return nodes_.size() - 1;
}

void LabOriginalLimits::FreeNode(size_t node_index) {
  base::SharedMutexGuard<base::MutexSharedType::kExclusive> lock(&mutex_);

  DCHECK_LT(node_index, nodes_.size());

  auto node_it = std::next(nodes_.begin(), node_index);

  // Shift elements by one (switch to std::shift_left is C++23).
  std::rotate(node_it, std::next(node_it, 1), nodes_.end());
  nodes_.pop_back();

  // Update indices in handles of the moved nodes.
  for (auto& node : base::make_iterator_range(
           std::next(nodes_.begin(), node_index), nodes_.end())) {
    DCHECK_NOT_NULL(node.handle);
    --node.handle->node_index_;
  }

  BumpVersion();
}

LabOriginalLimits::Snapshot LabOriginalLimits::CreateEmptySnapshot() {
  return {};
}

bool LabOriginalLimits::UpdateSnapshotIfNeeded(Snapshot& snapshot) {
  auto current_version = version_.load(std::memory_order_seq_cst);
  if (current_version == snapshot.version_) return false;

  snapshot.labs_.clear();
  snapshot.objects_.clear();

  base::SharedMutexGuard<base::MutexSharedType::kShared> lock(&mutex_);
  for (auto& node : nodes_) {
    snapshot.AddIfNeeded(node);
  }

  snapshot.version_ = current_version;
  return true;
}

bool LabOriginalLimits::UpdatePartialSnapshotIfNeeded(
    std::initializer_list<BaseHandle*> handles, Snapshot& snapshot) {
  auto current_version = version_.load(std::memory_order_seq_cst);
  if (current_version == snapshot.version_) return false;

  snapshot.labs_.clear();
  snapshot.objects_.clear();

  base::SharedMutexGuard<base::MutexSharedType::kShared> lock(&mutex_);
  for (auto* handle : handles) {
    DCHECK_NOT_NULL(handle);
    snapshot.AddIfNeeded(nodes_[handle->node_index_]);
  }

  snapshot.version_ = current_version;
  return true;
}

void LabOriginalLimits::UpdateLabLimits(size_t node_index, Address top,
                                        Address limit) {
  base::SharedMutexGuard<base::MutexSharedType::kExclusive> lock(&mutex_);
  DCHECK_LT(node_index, nodes_.size());
  auto& node = nodes_[node_index];
  node.lab.top = top;
  node.lab.limit = limit;
  BumpVersion();
}

void LabOriginalLimits::AdvanceTop(size_t node_index, Address top) {
  base::SharedMutexGuard<base::MutexSharedType::kExclusive> lock(&mutex_);
  DCHECK_LT(node_index, nodes_.size());
  auto& node = nodes_[node_index];
  DCHECK_LE(node.lab.top, top);
  DCHECK_GE(node.lab.limit, top);
  node.lab.top = top;
  BumpVersion();
}

void LabOriginalLimits::SetTop(size_t node_index, Address top) {
  base::SharedMutexGuard<base::MutexSharedType::kExclusive> lock(&mutex_);
  DCHECK_LT(node_index, nodes_.size());
  auto& node = nodes_[node_index];
  node.lab.top = top;
  BumpVersion();
}

LabOriginalLimits::Lab LabOriginalLimits::ExtractLab(size_t node_index) const {
  base::SharedMutexGuard<base::MutexSharedType::kShared> lock(&mutex_);
  DCHECK_LT(node_index, nodes_.size());
  auto& node = nodes_[node_index];
  return node.lab;
}

void LabOriginalLimits::SetHandleForNode(size_t node_index,
                                         BaseHandle& handle) {
  base::SharedMutexGuard<base::MutexSharedType::kShared> lock(&mutex_);
  DCHECK_LT(node_index, nodes_.size());
  auto& node = nodes_[node_index];
  node.handle = &handle;
}

LabOriginalLimits::BaseHandle::~BaseHandle() { limits_.FreeNode(node_index_); }

void LabOriginalLimits::LabHandle::UpdateLimits(Address top, Address limit) {
  limits_.UpdateLabLimits(node_index_, top, limit);
}

void LabOriginalLimits::LabHandle::AdvanceTop(Address top) {
  limits_.AdvanceTop(node_index_, top);
}

void LabOriginalLimits::LabHandle::SetTop(Address top) {
  limits_.SetTop(node_index_, top);
}

std::pair<Address, Address> LabOriginalLimits::LabHandle::top_and_limit()
    const {
  auto lab = limits_.ExtractLab(node_index_);
  return {lab.top, lab.limit};
}

void LabOriginalLimits::PendingObjectHandle::UpdateAddress(Address base) {
  reset_ = false;
  limits_.UpdateLabLimits(node_index_, base, base);
}

void LabOriginalLimits::PendingObjectHandle::Reset() {
  if (reset_) return;
  limits_.UpdateLabLimits(node_index_, kNullAddress, kNullAddress);
  reset_ = true;
}

Address LabOriginalLimits::PendingObjectHandle::address() const {
  if (reset_) return kNullAddress;
  auto [top, limit] = limits_.ExtractLab(node_index_);
  DCHECK_EQ(top, limit);
  return top;
}

void LabOriginalLimits::Snapshot::AddIfNeeded(Node& node) {
  // Don't take a snapshot of empty labs.
  if (!node.lab.top) {
    DCHECK(!node.lab.limit);
    return;
  }
  // TODO(v8:14158): Differentiate Labs from objects to be safe.
  if (node.lab.top == node.lab.limit) {
    objects_.emplace_back(node.lab.top);
  } else {
    labs_.emplace_back(Lab{node.lab.top, node.lab.limit});
  }
}

}  // namespace internal
}  // namespace v8
