// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MARKING_WORKLIST_H_
#define V8_HEAP_MARKING_WORKLIST_H_

#include <unordered_map>
#include <vector>

#include "src/heap/marking.h"
#include "src/heap/worklist.h"
#include "src/objects/heap-object.h"

namespace v8 {
namespace internal {

using MarkingWorklist = Worklist<HeapObject, 64>;
using EmbedderTracingWorklist = Worklist<HeapObject, 16>;

// The index of the main thread task used by concurrent/parallel GC.
const int kMainThreadTask = 0;

struct ContextWorklistPair {
  Address context;
  MarkingWorklist* worklist;
};

// A helper class that owns all marking worklists.
class V8_EXPORT_PRIVATE MarkingWorklistsHolder {
 public:
  ~MarkingWorklistsHolder();

  // Calls the specified callback on each element of the deques and replaces
  // the element with the result of the callback. If the callback returns
  // nullptr then the element is removed from the deque.
  // The callback must accept HeapObject and return HeapObject.
  template <typename Callback>
  void Update(Callback callback) {
    shared_.Update(callback);
    on_hold_.Update(callback);
    embedder_.Update(callback);
    for (auto cw : context_worklists_) {
      cw.worklist->Update(callback);
    }
  }

  MarkingWorklist* shared() { return &shared_; }
  MarkingWorklist* on_hold() { return &on_hold_; }
  EmbedderTracingWorklist* embedder() { return &embedder_; }

  const std::vector<ContextWorklistPair>& context_worklists() {
    return context_worklists_;
  }

  void Clear();
  void Print();

  void CreateContextWorklists(const std::vector<Address>& contexts);
  void ReleaseContextWorklists();

 private:
  // Prints the stats about the global pool of the worklist.
  void PrintWorklist(const char* worklist_name, MarkingWorklist* worklist);

  // Worklist used for most objects.
  MarkingWorklist shared_;

  // Concurrent marking uses this worklist to bail out of marking objects
  // in new space's linear allocation area. Used to avoid black allocation
  // for new space. This allow the compiler to remove write barriers
  // for freshly allocatd objects.
  MarkingWorklist on_hold_;

  // Worklist for objects that potentially require embedder tracing, i.e.,
  // these objects need to be handed over to the embedder to find the full
  // transitive closure.
  EmbedderTracingWorklist embedder_;

  // Per-context worklists
  std::vector<ContextWorklistPair> context_worklists_;
  std::vector<std::unique_ptr<MarkingWorklist>> worklists_;
};

// A thread-local view of the marking worklists.
class V8_EXPORT_PRIVATE MarkingWorklists {
 public:
  MarkingWorklists(int task_id, MarkingWorklistsHolder* holder);

  void Push(HeapObject object) {
    bool success = active_->Push(task_id_, object);
    USE(success);
    DCHECK(success);
  }

  bool Pop(HeapObject* object) {
    if (active_->Pop(task_id_, object)) return true;
    if (!per_context_mode_) return false;
    return PopContext(object);
  }

  void PushOnHold(HeapObject object) {
    bool success = on_hold_->Push(task_id_, object);
    USE(success);
    DCHECK(success);
  }

  bool PopOnHold(HeapObject* object) { return on_hold_->Pop(task_id_, object); }

  void PushEmbedder(HeapObject object) {
    bool success = embedder_->Push(task_id_, object);
    USE(success);
    DCHECK(success);
  }

  bool PopEmbedder(HeapObject* object) {
    return embedder_->Pop(task_id_, object);
  }

  void FlushToGlobal();
  bool IsEmpty();
  bool IsEmbedderEmpty();
  void MergeOnHold();
  void ShareWorkIfGlobalPoolIsEmpty();

  // Support for per-context worklists.
  Address Context() { return active_context_; }
  Address SwitchToContext(Address context) {
    if (context == active_context_) return context;
    return SwitchToContextSlow(context);
  }
  void SwitchToShared() { SwitchToContext(kSharedContext); }

 private:
  const Address kSharedContext = 0;
  bool PopContext(HeapObject* object);
  Address SwitchToContextSlow(Address context);
  MarkingWorklist* shared_;
  MarkingWorklist* on_hold_;
  EmbedderTracingWorklist* embedder_;
  MarkingWorklist* active_;
  Address active_context_;
  int task_id_;
  bool per_context_mode_;
  std::vector<ContextWorklistPair> context_worklists_;
  std::unordered_map<Address, MarkingWorklist*> worklist_by_context_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_MARKING_WORKLIST_H_
