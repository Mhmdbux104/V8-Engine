// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils.h"
#include "src/builtins/builtins.h"
#include "src/counters.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {

BUILTIN(JSSetAdd) {
  HandleScope scope(isolate);
  Handle<Object> receiver_obj = args.receiver();
  Handle<Object> key = args.at(1);
  if (!receiver_obj->IsJSSet()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kIncompatibleMethodReceiver,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  "Set.prototype.add"),
                              receiver_obj));
  }

  Handle<JSSet> receiver = Handle<JSSet>::cast(receiver_obj);

  // Normalize -0 to +0 as required by the spec.
  if (key->IsSmi()) {
    Handle<Smi> key_smi = Handle<Smi>::cast(key);
    if (key_smi->value() == -0) {
      key = handle(Object::cast(Smi::kZero), isolate);
    }
  }

  Handle<OrderedHashSet> table(OrderedHashSet::cast(receiver->table()));
  table = OrderedHashSet::Add(table, key);
  receiver->set_table(*table);
  return *receiver;
}

BUILTIN(JSSetHas) {
  HandleScope scope(isolate);
  Handle<Object> receiver_obj = args.receiver();
  Handle<Object> key = args.at(1);
  if (!receiver_obj->IsJSSet()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kIncompatibleMethodReceiver,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  "Set.prototype.add"),
                              receiver_obj));
  }

  Handle<JSSet> receiver = Handle<JSSet>::cast(receiver_obj);
  Handle<OrderedHashSet> table(OrderedHashSet::cast(receiver->table()));
  return isolate->heap()->ToBoolean(OrderedHashSet::HasKey(table, key));
}

BUILTIN(JSSetDelete) {
  HandleScope scope(isolate);
  Handle<Object> receiver_obj = args.receiver();
  Handle<Object> key = args.at(1);
  if (!receiver_obj->IsJSSet()) {
    THROW_NEW_ERROR_RETURN_FAILURE(
        isolate, NewTypeError(MessageTemplate::kIncompatibleMethodReceiver,
                              isolate->factory()->NewStringFromAsciiChecked(
                                  "Set.prototype.add"),
                              receiver_obj));
  }

  Handle<JSSet> receiver = Handle<JSSet>::cast(receiver_obj);
  Handle<OrderedHashSet> table(OrderedHashSet::cast(receiver->table()));
  bool removed = OrderedHashSet::Remove(table, key);
  table = OrderedHashSet::Shrink(table);
  receiver->set_table(*table);
  return isolate->heap()->ToBoolean(removed);
}

}  // namespace internal
}  // namespace v8
