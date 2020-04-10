// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_INTERNAL_PERSISTENT_NODE_H_
#define INCLUDE_CPPGC_INTERNAL_PERSISTENT_NODE_H_

#include <array>
#include <memory>
#include <vector>

#include "include/cppgc/trace-trait.h"
#include "include/v8config.h"

namespace cppgc {

class Visitor;

namespace internal {

// PersistentNode represesents a variant of two states:
// 1) traceable node with a back pointer to the Persistent object;
// 2) freelist entry.
class PersistentNode final {
 public:
  PersistentNode() = default;

  PersistentNode(const PersistentNode&) = delete;
  PersistentNode& operator=(const PersistentNode&) = delete;

  void Initialize(void* owner, TraceCallback trace) {
    owner_ = owner;
    trace_ = trace;
  }

  void UpdateOwner(void* owner) { owner_ = owner; }

  void SetFreeListNext(PersistentNode* node) {
    owner_ = node;
    trace_ = nullptr;
  }

  PersistentNode* FreeListNext() {
    return static_cast<PersistentNode*>(owner_);
  }

  void Trace(Visitor* visitor) const { trace_(visitor, owner_); }

  bool IsUsed() const { return trace_; }

 private:
  // If this PersistentNode is in use:
  //   - owner_ points to the corresponding Persistent handle.
  //   - trace_ points to the trace method.
  // If this PersistentNode is freed:
  //   - owner_ points to the next freed PersistentNode.
  //   - trace_ is nullptr.
  void* owner_ = nullptr;
  TraceCallback trace_ = nullptr;
};

class V8_EXPORT PersistentRegion {
  using PersistentNodeSlots = std::array<PersistentNode, 256u>;

 public:
  PersistentRegion() = default;

  PersistentRegion(const PersistentRegion&) = delete;
  PersistentRegion& operator=(const PersistentRegion&) = delete;

  PersistentNode* AllocateNode(void* owner, TraceCallback trace) {
    if (!free_list_head_) {
      EnsureNodeSlots();
    }
    PersistentNode* node = free_list_head_;
    free_list_head_ = free_list_head_->FreeListNext();
    node->Initialize(owner, trace);
    return node;
  }

  void FreeNode(PersistentNode* node) {
    node->SetFreeListNext(free_list_head_);
    free_list_head_ = node;
  }

  void Trace(Visitor*);

  size_t NodesInUse() const;

 private:
  void EnsureNodeSlots();

  std::vector<std::unique_ptr<PersistentNodeSlots>> nodes_;
  PersistentNode* free_list_head_ = nullptr;
};

}  // namespace internal

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_INTERNAL_PERSISTENT_NODE_H_
