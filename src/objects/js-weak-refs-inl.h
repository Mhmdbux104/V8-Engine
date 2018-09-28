// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_WEAK_REFS_INL_H_
#define V8_OBJECTS_JS_WEAK_REFS_INL_H_

#include "src/api-inl.h"
#include "src/objects/js-weak-refs.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

ACCESSORS(JSWeakFactory, cleanup, Object, kCleanupOffset)
ACCESSORS(JSWeakFactory, cells, Object, kCellsOffset)
ACCESSORS(JSWeakFactory, cleared_cells, Object, kClearedCellsOffset)
CAST_ACCESSOR(JSWeakFactory)

ACCESSORS(JSWeakCell, factory, JSWeakFactory, kFactoryOffset)
ACCESSORS(JSWeakCell, object, Object, kObjectOffset)
ACCESSORS(JSWeakCell, next, Object, kNextOffset)
ACCESSORS(JSWeakCell, prev, Object, kPrevOffset)
CAST_ACCESSOR(JSWeakCell)

void JSWeakCell::NullifyAndScheduleCleanupTaskIfNeeded(Isolate* isolate) {
  DCHECK(object()->IsHeapObject());
  set_object(Smi::kZero);

  // Remove from the JSWeakCell from the "cells" list of its JSWeakFactory and
  // insert it into the "cleared" list.
  if (prev()->IsJSWeakCell()) {
    JSWeakCell* prev_cell = JSWeakCell::cast(prev());
    prev_cell->set_next(next());
  }
  if (next()->IsJSWeakCell()) {
    JSWeakCell* next_cell = JSWeakCell::cast(next());
    next_cell->set_prev(prev());
  }

  set_prev(Smi::kZero);
  Object* cleared_head = factory()->cleared_cells();
  if (cleared_head->IsJSWeakCell()) {
    JSWeakCell::cast(cleared_head)->set_prev(this);
  } else {
    // This is the first WeakCell needing cleanup.
    factory()->ScheduleCleanupTask(isolate);
  }
  set_next(factory()->cleared_cells());
  factory()->set_cleared_cells(this);
}

JSWeakFactory::CleanupTask::CleanupTask(Isolate* isolate,
                                        Handle<JSObject> factory)
    : isolate_(isolate) {
  Local<v8::Object> local = Utils::ToLocal(factory);
  factory_.Reset(reinterpret_cast<v8::Isolate*>(isolate_), local);
}

void JSWeakFactory::CleanupTask::Run() {
  DCHECK(FLAG_harmony_weak_refs);
  HandleScope handle_scope(isolate_);
  Handle<JSWeakFactory> factory =
      Handle<JSWeakFactory>::cast(Utils::OpenPersistent(factory_));
  Handle<JSFunction> cleanup(JSFunction::cast(factory->cleanup()), isolate_);
  Handle<Context> context(cleanup->context(), isolate_);
  Local<v8::Context> v8_context = Utils::ToLocal(context);
  v8::Context::Scope context_scope(v8_context);
  Handle<Object> receiver = isolate_->global_proxy();
  v8::Local<v8::Value> result;
  bool has_pending_exception = !ToLocal<Value>(
      Execution::Call(isolate_, cleanup, receiver, 0, nullptr), &result);
  USE(has_pending_exception);
  // FIXME: construct the iterator
  // FIXME: what if the execution fails? When can the execution fail?
}

void JSWeakFactory::ScheduleCleanupTask(Isolate* isolate) {
  v8::Platform* platform = V8::GetCurrentPlatform();
  v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate);
  platform->CallOnForegroundThread(
      v8_isolate, new CleanupTask(isolate, Handle<JSObject>(this, isolate)));
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_WEAK_REFS_INL_H_
