// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HANDLES_SHARED_OBJECT_CONVEYORS_H_
#define V8_HANDLES_SHARED_OBJECT_CONVEYORS_H_

#include <memory>
#include <vector>

#include "src/base/macros.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {

class PersistentHandles;

// Wrapper around PersistentHandles that is used to convey shared objects
// (i.e. keep them alive) from a ValueSerializer to a ValueDeserializer for APIs
// like postMessage.
//
// The conveyor must be allocated in an isolate that remains alive until the
// ValueDeserializer in the receiving isolate finishes processing the message.
//
// Each conveyor has an id that is stable across GCs. Each shared object that is
// conveyed is gets an id pair (conveyor_id, object_id). Once all objects in a
// conveyor are received, the conveyor is deleted and its id may be reused for
// future conveyance.
//
// TODO(v8:12547): Currently the shared isolate owns all the conveyors. Change
// the owner to the main isolate once the shared isolate is removed.
class SharedObjectConveyors {
 public:
  // Creating and destroying conveyors is threadsafe and may be called from
  // multiple threads.
  uint32_t NewConveyor(Isolate* isolate);
  void DeleteConveyor(uint32_t conveyor_id);

  // PersistSharedObject and GetPersistedSharedObject are not threadsafe. A
  // particular conveyor is used by a single thread at a time, either during
  // sending a message or receiving a message.
  uint32_t PersistSharedObject(uint32_t conveyor_id, HeapObject shared_object);
  HeapObject GetPersistedSharedObject(uint32_t conveyor_id, uint32_t object_id);

 private:
  struct ConveyorHandles {
    ConveyorHandles(Isolate* isolate, uint32_t id);

    ConveyorHandles(const ConveyorHandles&) = delete;
    ConveyorHandles& operator=(const ConveyorHandles&) = delete;

    uint32_t Put(HeapObject shared_object);
    HeapObject Get(uint32_t object_id);

    const uint32_t id;
    std::unique_ptr<PersistentHandles> persistent_handles;
    std::vector<Handle<HeapObject>> shared_objects;
  };

  ConveyorHandles* GetConveyor(uint32_t conveyor_id);

  base::Mutex conveyors_mutex_;
  std::vector<std::unique_ptr<ConveyorHandles>> conveyors_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HANDLES_SHARED_OBJECT_CONVEYORS_H_
