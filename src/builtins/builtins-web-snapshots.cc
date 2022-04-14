// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
#include "src/builtins/builtins.h"
#include "src/logging/counters.h"
#include "src/objects/js-array-buffer-inl.h"
#include "src/objects/objects-inl.h"
#include "src/web-snapshot/web-snapshot.h"

namespace v8 {
namespace internal {

BUILTIN(WebSnapshotDeserialize) {
  HandleScope scope(isolate);
  Handle<Object> source = args.atOrUndefined(isolate, 1);
  if (!source->IsJSArrayBuffer()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument));
  }
  Handle<JSArrayBuffer> buffer = Handle<JSArrayBuffer>::cast(source);
  std::shared_ptr<BackingStore> backing_store = buffer->GetBackingStore();
  if (backing_store.get() == nullptr) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidArgument));
  }
  const uint8_t* data =
      reinterpret_cast<uint8_t*>(backing_store->buffer_start());
  WebSnapshotDeserializer deserializer(reinterpret_cast<v8::Isolate*>(isolate),
                                       data, backing_store->byte_length());
  if (deserializer.Deserialize()) {
    return ReadOnlyRoots(isolate).undefined_value();
  }
  DCHECK(isolate->has_pending_exception());
  return ReadOnlyRoots(isolate).exception();
}

}  // namespace internal
}  // namespace v8
