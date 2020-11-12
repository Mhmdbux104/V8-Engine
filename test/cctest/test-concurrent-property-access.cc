// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <atomic>
#include <unordered_set>

#include "src/api/api.h"
#include "src/base/platform/semaphore.h"
#include "src/handles/handles-inl.h"
#include "src/handles/local-handles-inl.h"
#include "src/handles/persistent-handles.h"
#include "src/heap/heap.h"
#include "src/heap/local-heap.h"
#include "src/objects/js-array-inl.h"
#include "src/objects/js-array.h"
#include "test/cctest/cctest.h"
#include "test/cctest/heap/heap-utils.h"

namespace v8 {
namespace internal {

namespace {

// kCycles is large enough to ensure we see every state we are interested in.
// const int kCycles = 1000;

class ConcurrentPropertyAccessThread final : public v8::base::Thread {
 public:
  ConcurrentPropertyAccessThread(Heap* heap, base::Semaphore* sema_started,
                                 std::unique_ptr<PersistentHandles> ph,
                                 Handle<JSArray> objs)
      : v8::base::Thread(base::Thread::Options("ThreadWithLocalHeap")),
        heap_(heap),
        objs_(objs),
        ph_(std::move(ph)),
        sema_started_(sema_started) {}

  // modeled after GetOwnElementFromHeap in js-heap-broker.cc
  base::Optional<Object> GetOwnElementFromHeap(LocalIsolate* local_isolate,
                                               Isolate* isolate,
                                               Handle<JSObject> receiver,
                                               uint32_t index,
                                               bool constant_only) {
    if (!receiver->IsJSReceiver()) return base::nullopt;
    Map map = receiver->synchronized_map();
    InstanceType instance_type = map.instance_type();
    if (IsSpecialReceiverInstanceType(instance_type)) return base::nullopt;
    if (map.IsSpecialReceiverMap()) return base::nullopt;
    if (map.has_typed_array_elements()) return base::nullopt;

    // Exclude the global object
    // TODO(mvstanton) come back to this, we do need to handle such lookups.
    if (map.IsJSGlobalProxyMap()) return base::nullopt;

    bool has_property_ = false;
    InternalIndex number_ = InternalIndex::NotFound();

    // At this time, only support FastPackedSmiElementsAccessor
    if (!map.has_fast_smi_elements()) return base::nullopt;
    ElementsAccessor* accessor = ElementsAccessor::ForKind(map.elements_kind());
    {
      base::SharedMutexGuard<base::kExclusive> shared_mutex_guard(
          isolate->migration_access());
      // Make sure the map didn't change.
      if (receiver->synchronized_map() != map) return base::nullopt;
      FixedArrayBase backing_store = receiver->elements(isolate);

      if (local_isolate->heap()->heap()->IsPendingAllocation(backing_store)) {
        // Sorry, the backing_store is too new to safely examine from a
        // background thread.
        return base::nullopt;
      }

      // TODO(mvstanton): can we/should we read the value under the lock? It
      // is not necessary to do if instance re-writing makes a new array
      // when moving from fast to slow or slow to fast, as long as we don't
      // re-read the backing store (find out).
      number_ =
          accessor->GetEntryForIndex(isolate, *receiver, backing_store, index);
      if (number_.is_not_found()) return base::nullopt;

      // TODO(mvstanton): I'd like to be able to pass backing_store to
      // GetDetails() so it isn't re-read.
      PropertyDetails property_details_ =
          accessor->GetDetails(*receiver, number_);
      if (map.has_frozen_elements()) {
        property_details_ = property_details_.CopyAddAttributes(FROZEN);
      } else if (map.has_sealed_elements()) {
        property_details_ = property_details_.CopyAddAttributes(SEALED);
      }
      has_property_ = true;
      if (property_details_.kind() != v8::internal::kData) return base::nullopt;
      if (property_details_.kind() == v8::internal::kData &&
          (!constant_only || (property_details_.IsReadOnly() &&
                              !property_details_.IsConfigurable()))) {
        // TODO(mvstanton): I'd like to pass backing_store to Get() so it isn't
        // re-read.
        Handle<Object> value = accessor->Get(local_isolate, receiver, number_);
        return *value;
      }
    }

    return base::nullopt;
  }

  void Run() override {
    Isolate* isolate = heap_->isolate();
    // LocalHeap local_heap(heap_, ThreadKind::kBackground, std::move(ph_));
    LocalIsolate local_isolate(isolate, ThreadKind::kBackground);
    local_isolate.heap()->AttachPersistentHandles(std::move(ph_));
    UnparkedScope scope(local_isolate.heap());

    // ConcurrentPropertyAccessThread signals that it's beginning it's loop.
    sema_started_->Signal();

    // For now, just try to read the first element in that array.
    // we pass false for constant_only because we know objs_ is a COW array.
    GetOwnElementFromHeap(&local_isolate, isolate, objs_, 0, false);
    CHECK(!ph_);
    ph_ = local_isolate.heap()->DetachPersistentHandles();
  }

  Heap* heap_;
  Handle<JSArray> objs_;
  std::unique_ptr<PersistentHandles> ph_;
  base::Semaphore* sema_started_;
};

// Verify that a LoadIC can be cycled through different states and safely
// read on a background thread.
TEST(CheckElementAccess) {
  CcTest::InitializeVM();
  FLAG_local_heaps = true;
  FLAG_lazy_feedback_allocation = false;
  Isolate* isolate = CcTest::i_isolate();

  std::unique_ptr<PersistentHandles> ph = isolate->NewPersistentHandles();
  HandleScope handle_scope(isolate);

  Handle<JSObject> objs = Handle<JSObject>::cast(
      Utils::OpenHandle(*CompileRun("function init() {"
                                    "  let a = [1, 2, 3];"
                                    /*
                                    "  let a = [[1, 2, 3],"
                                    "           new Array(1, 2, 3),"
                                    "           [1, , 3]];"
                                    */
                                    "  return a;"
                                    "}"
                                    "objs = init();"
                                    "objs;")));

  // Now the basic environment is set up. Start the worker thread.
  base::Semaphore sema_started(0);
  Handle<JSArray> persistent_objs = Handle<JSArray>::cast(ph->NewHandle(objs));

  // objs should be a COW array at first.
  Handle<FixedArrayBase> elements(objs->elements(), isolate);
  CHECK(elements->length() > 0 &&
        elements->map() == ReadOnlyRoots(isolate).fixed_cow_array_map());

  std::unique_ptr<ConcurrentPropertyAccessThread> thread(
      new ConcurrentPropertyAccessThread(isolate->heap(), &sema_started,
                                         std::move(ph), persistent_objs));
  CHECK(thread->Start());
  sema_started.Wait();

  // Cause individual arrays to change randomly.
  /*
  for (int i = 0; i < kCycles; i++) {
    int length = persistent_objs->length();
    int r = rand() % length;

  }
  */

  thread->Join();
}

}  // anonymous namespace

}  // namespace internal
}  // namespace v8
