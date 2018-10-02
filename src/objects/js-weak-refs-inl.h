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

JSWeakFactory::CleanupTask::CleanupTask(Isolate* isolate,
                                        Handle<JSObject> factory,
                                        Handle<Context> native_context)
    : isolate_(isolate) {
  Local<v8::Object> factory_local = Utils::ToLocal(factory);
  factory_.Reset(reinterpret_cast<v8::Isolate*>(isolate_), factory_local);
  Local<v8::Context> native_context_local = Utils::ToLocal(native_context);
  native_context_.Reset(reinterpret_cast<v8::Isolate*>(isolate_),
                        native_context_local);
}

void JSWeakFactory::ScheduleCleanupTask(Handle<JSWeakFactory> factory,
                                        Isolate* isolate) {
  v8::Platform* platform = V8::GetCurrentPlatform();
  v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate);
  platform->CallOnForegroundThread(
      v8_isolate, new CleanupTask(isolate, Handle<JSObject>::cast(factory),
                                  isolate->native_context()));
}

void JSWeakCell::NullifyAndScheduleCleanupTaskIfNeeded(Handle<JSWeakCell> cell,
                                                       Isolate* isolate) {
  DCHECK(cell->object()->IsHeapObject());
  cell->set_object(Smi::kZero);

  // Remove from the JSWeakCell from the "cells" list of its JSWeakFactory and
  // insert it into the "cleared" list.
  if (cell->prev()->IsJSWeakCell()) {
    Handle<JSWeakCell> prev_cell =
        handle(JSWeakCell::cast(cell->prev()), isolate);
    prev_cell->set_next(cell->next());
  }
  if (cell->next()->IsJSWeakCell()) {
    Handle<JSWeakCell> next_cell =
        handle(JSWeakCell::cast(cell->next()), isolate);
    next_cell->set_prev(cell->prev());
  }

  cell->set_prev(ReadOnlyRoots(isolate).undefined_value());
  Handle<JSWeakFactory> factory = handle(cell->factory(), isolate);
  Handle<Object> cleared_head = handle(factory->cleared_cells(), isolate);
  if (cleared_head->IsJSWeakCell()) {
    Handle<JSWeakCell>::cast(cleared_head)->set_prev(*cell);
  } else {
    // This is the first WeakCell needing cleanup.
    JSWeakFactory::ScheduleCleanupTask(factory, isolate);
  }
  cell->set_next(factory->cleared_cells());
  factory->set_cleared_cells(*cell);
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_WEAK_REFS_INL_H_
