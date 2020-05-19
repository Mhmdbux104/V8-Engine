// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <memory>

#include "src/api/api.h"
#include "src/base/platform/condition-variable.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/semaphore.h"
#include "src/compiler/heap-refs.h"
#include "src/compiler/js-heap-broker.h"
#include "src/handles/handles-inl.h"
#include "src/handles/local-handles-inl.h"
#include "src/handles/persistent-handles.h"
#include "src/heap/heap.h"
#include "src/heap/local-heap.h"
#include "src/heap/safepoint.h"
#include "src/objects/heap-number.h"
#include "test/cctest/cctest.h"
#include "test/cctest/heap/heap-utils.h"

namespace v8 {
namespace internal {

static constexpr int kNumHandles = kHandleBlockSize * 2 + kHandleBlockSize / 2;

namespace {

//
// Helper functions.
//

Handle<String> MakeString(const char* str) {
  Isolate* isolate = CcTest::i_isolate();
  Factory* factory = isolate->factory();
  return factory->InternalizeUtf8String(str);
}

Handle<String> MakeName(const char* str, int suffix) {
  EmbeddedVector<char, 128> buffer;
  SNPrintF(buffer, "%s%d", str, suffix);
  return MakeString(buffer.begin());
}

// Returns true iff it can find {name} in {map}.
// TODO(solanes): add the prototype chain walk
bool FindPropertyAccessInfo(Handle<Map> map, Handle<Name> name) {
  CHECK(name->IsUniqueName());
  Isolate* isolate = CcTest::i_isolate();

  // Lookup the named property on the {map}.
  Handle<DescriptorArray> descriptors(map->instance_descriptors(), isolate);
  InternalIndex const number = descriptors->Search(*name, *map);
  if (number.is_found()) {
    PropertyDetails const details = descriptors->GetDetails(number);
    if (details.location() == kField) {
      DCHECK_EQ(details.kind(), kData);
      return true;
    } else {
      DCHECK_EQ(kDescriptor, details.location());
      DCHECK_EQ(kAccessor, details.kind());
      return true;
    }
  }

  // TODO(solanes): Add the prototype chain walk.
  return false;
}

// name is ignored but we keep it so both functions have the same signature.
bool WalkPrototypeChain(Handle<Map> map, Handle<Name> name) {
  Isolate* isolate = CcTest::i_isolate();
  i::Zone zone(isolate->allocator(), ZONE_NAME);
  compiler::JSHeapBroker broker(isolate, &zone, false, false);

  // Walk up the prototype chain all the way to the top.
  while (!(map->prototype().IsNull(isolate))) {
    if (!map->prototype().IsJSObject()) {
      return true;
    }

    CHECK(map->prototype().IsJSObject());
    Handle<JSObject> map_prototype(JSObject::cast(map->prototype()), isolate);
    CHECK(!map_prototype->map().is_deprecated());
    map = handle(map_prototype->map(), isolate);

    // Successful lookup on prototype chain needs to guarantee that all
    // the prototypes up to the holder have stable maps. Let us make sure
    // the prototype maps are stable here.
    // TODO(solanes): the map is not stable. Is this expected?
    // CHECK(map->is_stable());
  }

  return true;
}

typedef bool (*FunctionType)(Handle<Map>, Handle<Name>);

class PersistentHandlesThread final : public v8::base::Thread {
 public:
  PersistentHandlesThread(Heap* heap, std::vector<Handle<JSObject>> handles,
                          std::unique_ptr<PersistentHandles> ph, Address object,
                          Handle<Name> name, FunctionType function,
                          base::Semaphore* sema_started,
                          base::Semaphore* sema_gc_finished)
      : v8::base::Thread(base::Thread::Options("ThreadWithLocalHeap")),
        heap_(heap),
        handles_(std::move(handles)),
        ph_(std::move(ph)),
        object_(object),
        name_(name),
        function_(function),
        sema_started_(sema_started),
        sema_gc_finished_(sema_gc_finished) {}

  void Run() override {
    LocalHeap local_heap(heap_, std::move(ph_));
    LocalHandleScope scope(&local_heap);
    Isolate* isolate = CcTest::i_isolate();

    for (int i = 0; i < kNumHandles; i++) {
      handles_.push_back(
          Handle<JSObject>::cast(local_heap.NewPersistentHandle(object_)));
    }

    sema_started_->Signal();

    {
      ParkedScope scope(&local_heap);
      sema_gc_finished_->Wait();
    }

    for (Handle<JSObject> handle : handles_) {
      Handle<Map> map(handle->map(), isolate);
      CHECK(function_(map, name_));
    }

    CHECK_EQ(handles_.size(), kNumHandles * 2);

    CHECK(!ph_);
    ph_ = local_heap.DetachPersistentHandles();
  }

  Heap* heap_;
  std::vector<Handle<JSObject>> handles_;
  std::unique_ptr<PersistentHandles> ph_;
  Address object_;
  Handle<Name> name_;
  FunctionType function_;
  base::Semaphore* sema_started_;
  base::Semaphore* sema_gc_finished_;
};

TEST(CreatePersistentHandlesFlatObject) {
  CcTest::InitializeVM();
  FLAG_local_heaps = true;
  Isolate* isolate = CcTest::i_isolate();

  Address object = kNullAddress;
  std::unique_ptr<PersistentHandles> ph = isolate->NewPersistentHandles();
  std::vector<Handle<JSObject>> handles;

  auto factory = isolate->factory();
  HandleScope handle_scope(isolate);

  Handle<JSFunction> function =
      factory->NewFunctionForTest(factory->empty_string());
  Handle<JSObject> js_object = factory->NewJSObject(function);
  Handle<String> name = MakeString("property");
  Handle<Object> value = MakeString("dummy_value");
  // For the default constructor function no in-object properties are reserved
  // hence adding a single property will initialize the property-array.
  JSObject::DefinePropertyOrElementIgnoreAttributes(js_object, name, value,
                                                    NONE)
      .Check();

  // Force binary search while searching the property
  for (int i = 0; i < 10; ++i) {
    Handle<String> filler_name = MakeName("filler_property_", i);
    Handle<Object> filler_value = MakeString("dummy_value");
    JSObject::DefinePropertyOrElementIgnoreAttributes(js_object, filler_name,
                                                      filler_value, NONE)
        .Check();
  }
  CHECK_EQ(js_object->map().NumberOfOwnDescriptors(), 11);

  object = js_object->ptr();

  for (int i = 0; i < kNumHandles; i++) {
    handles.push_back(Handle<JSObject>::cast(ph->NewHandle(object)));
  }

  Address name_object = name->ptr();
  Handle<Name> persistent_name = Handle<Name>::cast(ph->NewHandle(name_object));

  base::Semaphore sema_started(0);
  base::Semaphore sema_gc_finished(0);

  // pass persistent handles to background thread
  std::unique_ptr<PersistentHandlesThread> thread(new PersistentHandlesThread(
      isolate->heap(), std::move(handles), std::move(ph), object,
      persistent_name, FindPropertyAccessInfo, &sema_started,
      &sema_gc_finished));
  CHECK(thread->Start());

  sema_started.Wait();

  CcTest::CollectAllGarbage();

  // Tried filling the descriptor array even more to trigger tsan.
  for (int i = 10; i < 100; ++i) {
    Handle<String> filler_name = MakeName("filler_property_", i);
    Handle<Object> filler_value = MakeString("dummy_value");
    JSObject::DefinePropertyOrElementIgnoreAttributes(js_object, filler_name,
                                                      filler_value, NONE)
        .Check();
  }
  CHECK_EQ(js_object->map().NumberOfOwnDescriptors(), 101);

  sema_gc_finished.Signal();

  thread->Join();

  // get persistent handles back to main thread
  ph = std::move(thread->ph_);
  ph->NewHandle(js_object->ptr());
}

TEST(CreatePersistentHandlesPrototypeWalk) {
  CcTest::InitializeVM();
  FLAG_local_heaps = true;
  Isolate* isolate = CcTest::i_isolate();

  Address object = kNullAddress;
  std::unique_ptr<PersistentHandles> ph = isolate->NewPersistentHandles();
  std::vector<Handle<JSObject>> handles;

  auto factory = isolate->factory();
  HandleScope handle_scope(isolate);

  Handle<JSFunction> function =
      factory->NewFunctionForTest(factory->empty_string());
  Handle<JSObject> js_object = factory->NewJSObject(function);

  object = js_object->ptr();

  for (int i = 0; i < kNumHandles; i++) {
    handles.push_back(Handle<JSObject>::cast(ph->NewHandle(object)));
  }

  Handle<String> name = MakeString("property");
  Address name_object = name->ptr();
  Handle<Name> persistent_name = Handle<Name>::cast(ph->NewHandle(name_object));

  base::Semaphore sema_started(0);
  base::Semaphore sema_gc_finished(0);

  // pass persistent handles to background thread
  std::unique_ptr<PersistentHandlesThread> thread(new PersistentHandlesThread(
      isolate->heap(), std::move(handles), std::move(ph), object,
      persistent_name, WalkPrototypeChain, &sema_started, &sema_gc_finished));
  CHECK(thread->Start());

  sema_started.Wait();

  CcTest::CollectAllGarbage();
  sema_gc_finished.Signal();

  thread->Join();

  // get persistent handles back to main thread
  ph = std::move(thread->ph_);
  ph->NewHandle(js_object->ptr());
}

}  // anonymous namespace

}  // namespace internal
}  // namespace v8
