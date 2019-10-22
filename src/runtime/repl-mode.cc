// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/runtime/repl-mode.h"

#include "src/execution/isolate.h"
#include "src/handles/handles.h"
#include "src/heap/factory.h"
#include "src/ic/ic.h"
#include "src/objects/contexts.h"
#include "src/objects/js-objects.h"
#include "src/objects/lookup-inl.h"
#include "src/objects/objects.h"
#include "src/objects/string.h"
#include "src/roots/roots-inl.h"

namespace v8 {
namespace internal {

namespace {

MaybeHandle<Object> DeclareLet(Isolate* isolate, Handle<String> name,
                               Handle<Object> initial_value) {
  Handle<JSObject> global_repl_object = isolate->global_repl_object();
  if (JSReceiver::HasOwnProperty(global_repl_object, name).ToChecked()) {
    // The let was already declared.
    return ReadOnlyRoots(isolate).undefined_value_handle();
  }

  // Check if something in the ScriptContextTable has a name clash. This will
  // happen for top-level non-REPL mode lets, and all top-level consts.
  Handle<JSGlobalObject> global = isolate->global_object();
  Handle<ScriptContextTable> script_contexts(
      global->native_context().script_context_table(), isolate);
  ScriptContextTable::LookupResult lookup;
  if (ScriptContextTable::Lookup(isolate, *script_contexts, *name, &lookup)) {
    THROW_NEW_ERROR(isolate,
                    NewSyntaxError(MessageTemplate::kVarRedeclaration, name),
                    Object);
  }

  LookupIterator it(global, name, global, LookupIterator::OWN_SKIP_INTERCEPTOR);
  Maybe<PropertyAttributes> maybe = JSReceiver::GetPropertyAttributes(&it);
  if (maybe.IsNothing()) return ReadOnlyRoots(isolate).exception_handle();
  if ((maybe.FromJust() & DONT_DELETE) != 0) {
    THROW_NEW_ERROR(isolate,
                    NewSyntaxError(MessageTemplate::kVarRedeclaration, name),
                    Object);
  }
  JSGlobalObject::InvalidatePropertyCell(global, name);

  JSObject::AddProperty(isolate, global_repl_object, name, initial_value,
                        PropertyAttributes::NONE);
  return ReadOnlyRoots(isolate).undefined_value_handle();
}

}  // namespace

MaybeHandle<Object> ReplMode::DeclareLetStoreUndefined(Isolate* isolate,
                                                       Handle<String> name) {
  return DeclareLet(isolate, name,
                    ReadOnlyRoots(isolate).undefined_value_handle());
}

MaybeHandle<Object> ReplMode::DeclareLetStoreTheHole(Isolate* isolate,
                                                     Handle<String> name) {
  return DeclareLet(isolate, name,
                    ReadOnlyRoots(isolate).the_hole_value_handle());
}

MaybeHandle<Object> ReplMode::LoadLet(Isolate* isolate, Handle<String> name) {
  Handle<JSObject> global_repl_object = isolate->global_repl_object();
  if (JSReceiver::HasOwnProperty(global_repl_object, name).ToChecked()) {
    Handle<Object> let_value;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, let_value,
        JSObject::GetProperty(isolate, global_repl_object, name), Object);
    // Emulate temporal dead-zone. When we declare variables via DeclareLet
    // we set the value to the hole, so a read of the hole means no write has
    // happened yet.
    if (let_value->IsTheHole(isolate)) {
      THROW_NEW_ERROR(
          isolate,
          NewReferenceError(MessageTemplate::kAccessedUninitializedVariable,
                            name),
          Object);
    }
    return let_value;
  }

  // The let has not been declared. Go to the ScriptContextTable then global.
  MaybeHandle<Object> result = LoadGlobalSlow(isolate, name);
  if (result.is_null()) {
    THROW_NEW_ERROR(
        isolate, NewReferenceError(MessageTemplate::kNotDefined, name), Object);
  }
  return result;
}

MaybeHandle<Object> ReplMode::StoreLet(Isolate* isolate, Handle<String> name,
                                       Handle<Object> value, bool hole_check) {
  Handle<JSObject> global_repl_object = isolate->global_repl_object();
  if (JSReceiver::HasOwnProperty(global_repl_object, name).ToChecked()) {
    if (hole_check) {
      Handle<Object> let_value;
      ASSIGN_RETURN_ON_EXCEPTION(
          isolate, let_value,
          JSObject::GetProperty(isolate, global_repl_object, name), Object);
      // Emulate temporal dead-zone.
      if (let_value->IsTheHole(isolate)) {
        THROW_NEW_ERROR(
            isolate,
            NewReferenceError(MessageTemplate::kAccessedUninitializedVariable,
                              name),
            Object);
      }
    }

    return Object::SetProperty(isolate, global_repl_object, name, value);
  }

  // The let has not been declared. Go to the ScriptContextTable then global.
  return StoreGlobalSlow(isolate, name, value);
}

}  // namespace internal
}  // namespace v8
