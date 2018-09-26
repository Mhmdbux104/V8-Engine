// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/read-only-serializer.h"

#include "src/api.h"
#include "src/code-tracer.h"
#include "src/global-handles.h"
#include "src/objects-inl.h"
#include "src/snapshot/startup-serializer.h"
#include "src/v8threads.h"

namespace v8 {
namespace internal {

ReadOnlySerializer::ReadOnlySerializer(Isolate* isolate)
    : Serializer(isolate), can_be_rehashed_(true) {
  InitializeCodeAddressMap();
}

ReadOnlySerializer::~ReadOnlySerializer() {
  OutputStatistics("ReadOnlySerializer");
}

void ReadOnlySerializer::SerializeObject(HeapObject* obj, HowToCode how_to_code,
                                         WhereToPoint where_to_point,
                                         int skip) {
  DCHECK(!ObjectIsBytecodeHandler(obj));  // Only referenced in dispatch table.
  DCHECK(!obj->IsJSFunction());

  int root_index = root_index_map()->Lookup(obj);
  // We can only encode roots as such if it has already been serialized.
  // That applies to root indices below the wave front.
  if (root_index != RootIndexMap::kInvalidRootIndex) {
    if (root_has_been_serialized(root_index)) {
      PutRoot(root_index, obj, how_to_code, where_to_point, skip);
      return;
    }
  }

  if (SerializeReadOnlyObject(obj, how_to_code, where_to_point, skip)) return;

  UNREACHABLE();

  // EVERYTHING below this should be deleted. The object should be serialized by
  // the ObjectSerializer in SerializeReadOnlySpace.

  // FlushSkip(skip);

  // CheckRehashability(obj);

  // // Object has not yet been serialized.  Serialize it here.
  // ObjectSerializer object_serializer(this, obj, &sink_, how_to_code,
  //                                    where_to_point);
  // object_serializer.Serialize();
}

void ReadOnlySerializer::Synchronize(VisitorSynchronization::SyncTag tag) {
  sink_.Put(kSynchronize, "Synchronize");
}

void ReadOnlySerializer::SerializeReadOnlySpace() {
  Isolate* isolate = this->isolate();
  // No active threads.
  CHECK_NULL(isolate->thread_manager()->FirstThreadStateInUse());
  // No active or weak handles.
  CHECK(isolate->handle_scope_implementer()->blocks()->empty());

  for (Page* page : *isolate->heap()->read_only_space()) {
    HeapObjectIterator it(page);
    for (HeapObject* obj = it.Next(); obj != nullptr; obj = it.Next()) {
      ObjectSerializer object_serializer(this, obj, &sink_, kPlain,
                                         kStartOfObject);
      object_serializer.Serialize();
    }
  }

  Pad();
}

void ReadOnlySerializer::CheckRehashability(HeapObject* obj) {
  if (!can_be_rehashed_) return;
  if (!obj->NeedsRehashing()) return;
  if (obj->CanBeRehashed()) return;
  can_be_rehashed_ = false;
}

}  // namespace internal
}  // namespace v8
