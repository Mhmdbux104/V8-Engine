// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/handles/shared-object-conveyors.h"

#include "src/handles/persistent-handles.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

SharedObjectConveyors::ConveyorHandles::ConveyorHandles(Isolate* isolate,
                                                        uint32_t id)
    : id(id), persistent_handles(isolate->NewPersistentHandles()) {}

uint32_t SharedObjectConveyors::ConveyorHandles::Put(HeapObject shared_object) {
  DCHECK(shared_object.IsShared());
  uint32_t id = static_cast<uint32_t>(shared_objects.size());
  shared_objects.push_back(persistent_handles->NewHandle(shared_object));
  return id;
}

HeapObject SharedObjectConveyors::ConveyorHandles::Get(uint32_t object_id) {
  DCHECK_LT(object_id, shared_objects.size());
  return *shared_objects[object_id];
}

SharedObjectConveyors::ConveyorHandles* SharedObjectConveyors::GetConveyor(
    uint32_t conveyor_id) {
  base::MutexGuard guard(&conveyors_mutex_);
  DCHECK_LT(conveyor_id, conveyors_.size());
  ConveyorHandles* ret = conveyors_[conveyor_id].get();
  DCHECK_NOT_NULL(ret);
  DCHECK_EQ(ret->id, conveyor_id);
  return ret;
}

uint32_t SharedObjectConveyors::PersistSharedObject(uint32_t conveyor_id,
                                                    HeapObject shared_object) {
  return GetConveyor(conveyor_id)->Put(shared_object);
}

HeapObject SharedObjectConveyors::GetPersistedSharedObject(uint32_t conveyor_id,
                                                           uint32_t object_id) {
  return GetConveyor(conveyor_id)->Get(object_id);
}

uint32_t SharedObjectConveyors::NewConveyor(Isolate* isolate) {
  base::MutexGuard guard(&conveyors_mutex_);

  uint32_t id;
  if (conveyors_.empty()) {
    id = 0;
  } else {
    size_t i;
    for (i = 0; i < conveyors_.size(); i++) {
      if (conveyors_[i] == nullptr) break;
    }
    id = static_cast<uint32_t>(i);
  }

  auto handles = std::make_unique<ConveyorHandles>(isolate, id);
  if (id < conveyors_.size()) {
    conveyors_[id] = std::move(handles);
  } else {
    conveyors_.push_back(std::move(handles));
  }

  return id;
}

void SharedObjectConveyors::DeleteConveyor(uint32_t conveyor_id) {
  base::MutexGuard guard(&conveyors_mutex_);
  DCHECK_LT(conveyor_id, conveyors_.size());
  DCHECK_NOT_NULL(conveyors_[conveyor_id].get());
  DCHECK_EQ(conveyors_[conveyor_id]->id, conveyor_id);
  conveyors_[conveyor_id].reset(nullptr);
}

}  // namespace internal
}  // namespace v8
