// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils.h"
#include "src/builtins/builtins.h"

#include "src/objects-inl.h"

namespace v8 {
namespace internal {

namespace {

// If |key| has a hash code, returns true and stores the hash
// in |hash|. Otherwise, returns false.
bool GetExistingHash(Isolate* isolate, Handle<JSReceiver> key, int* hash) {
  Object* maybe_hash = JSReceiver::GetIdentityHash(isolate, key);
  if (!maybe_hash->IsSmi()) return false;
  *hash = Smi::cast(maybe_hash)->value();
  return true;
}

// Returns the value keyed by |key|, or the hole if |key| is not present.
Object* WeakCollectionLookup(Isolate* isolate,
                             Handle<JSWeakCollection> collection,
                             Handle<JSReceiver> key) {
  int hash;
  if (!GetExistingHash(isolate, key, &hash)) {
    return isolate->heap()->the_hole_value();
  }
  Handle<ObjectHashTable> table(ObjectHashTable::cast(collection->table()),
                                isolate);
  return table->Lookup(key, hash);
}

Object* WeakCollectionHas(Isolate* isolate, Handle<JSWeakCollection> collection,
                          Handle<JSReceiver> key) {
  Handle<Object> lookup(WeakCollectionLookup(isolate, collection, key),
                        isolate);
  return isolate->heap()->ToBoolean(!lookup->IsTheHole(isolate));
}

Object* WeakCollectionDelete(Isolate* isolate,
                             Handle<JSWeakCollection> collection,
                             Handle<JSReceiver> key) {
  int hash;
  if (!GetExistingHash(isolate, key, &hash)) {
    return isolate->heap()->false_value();
  }
  bool was_present = JSWeakCollection::Delete(collection, key, hash);
  return isolate->heap()->ToBoolean(was_present);
}

Object* WeakCollectionSet(Isolate* isolate, Handle<JSWeakCollection> collection,
                          Handle<JSReceiver> key, Handle<Object> value) {
  int hash = JSReceiver::GetOrCreateIdentityHash(isolate, key)->value();
  JSWeakCollection::Set(collection, key, value, hash);
  return *collection;
}
}  // anonymous namespace

BUILTIN(WeakMapGet) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(JSWeakMap, map, "WeakMap.prototype.get");
  if (!args.atOrUndefined(isolate, 1)->IsJSReceiver()) {
    return isolate->heap()->undefined_value();
  }
  Handle<JSReceiver> key = args.at<JSReceiver>(1);
  Handle<Object> lookup(WeakCollectionLookup(isolate, map, key), isolate);
  return lookup->IsTheHole(isolate) ? isolate->heap()->undefined_value()
                                    : *lookup;
}

BUILTIN(WeakMapHas) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(JSWeakMap, map, "WeakMap.prototype.has");
  if (!args.atOrUndefined(isolate, 1)->IsJSReceiver()) {
    return isolate->heap()->false_value();
  }
  Handle<JSReceiver> key = args.at<JSReceiver>(1);
  return WeakCollectionHas(isolate, map, key);
}

BUILTIN(WeakMapDelete) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(JSWeakMap, map, "WeakMap.prototype.delete");
  if (!args.atOrUndefined(isolate, 1)->IsJSReceiver()) {
    return isolate->heap()->false_value();
  }
  Handle<JSReceiver> key = args.at<JSReceiver>(1);
  return WeakCollectionDelete(isolate, map, key);
}

BUILTIN(WeakMapSet) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(JSWeakMap, map, "WeakMap.prototype.set");
  if (!args.atOrUndefined(isolate, 1)->IsJSReceiver()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidWeakMapKey));
  }
  Handle<JSReceiver> key = args.at<JSReceiver>(1);
  Handle<Object> value = args.atOrUndefined(isolate, 2);
  return WeakCollectionSet(isolate, map, key, value);
}

BUILTIN(WeakSetAdd) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(JSWeakSet, set, "WeakSet.prototype.set");
  if (!args.atOrUndefined(isolate, 1)->IsJSReceiver()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kInvalidWeakSetValue));
  }
  Handle<JSReceiver> key = args.at<JSReceiver>(1);
  return WeakCollectionSet(isolate, set, key, isolate->factory()->true_value());
}

BUILTIN(WeakSetDelete) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(JSWeakSet, set, "WeakSet.prototype.delete");
  if (!args.atOrUndefined(isolate, 1)->IsJSReceiver()) {
    return isolate->heap()->false_value();
  }
  Handle<JSReceiver> key = args.at<JSReceiver>(1);
  return WeakCollectionDelete(isolate, set, key);
}

BUILTIN(WeakSetHas) {
  HandleScope scope(isolate);
  CHECK_RECEIVER(JSWeakSet, set, "WeakSet.prototype.has");
  if (!args.atOrUndefined(isolate, 1)->IsJSReceiver()) {
    return isolate->heap()->false_value();
  }
  Handle<JSReceiver> key = args.at<JSReceiver>(1);
  return WeakCollectionHas(isolate, set, key);
}

}  // namespace internal
}  // namespace v8
