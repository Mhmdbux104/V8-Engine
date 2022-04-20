// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/isolate-inl.h"
#include "src/objects/js-atomics-synchronization-inl.h"

namespace v8 {
namespace internal {

// static
Handle<JSAtomicsMutex> JSAtomicsMutex::Create(Isolate* isolate) {
  auto* factory = isolate->factory();
  Handle<Map> map = isolate->js_atomics_mutex_map();
  Handle<JSAtomicsMutex> mutex = Handle<JSAtomicsMutex>::cast(
      factory->NewJSObjectFromMap(map, AllocationType::kSharedOld));
  mutex->set_mutex_word(base::parking_lot::WordMutex::kWordInitialValue);
  mutex->set_owner_thread_id(ThreadId::Invalid().ToInteger());
  return mutex;
}

}  // namespace internal
}  // namespace v8
