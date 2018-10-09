// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_WEAK_REFS_INL_H_
#define V8_OBJECTS_JS_WEAK_REFS_INL_H_

#include "src/objects/js-weak-refs.h"

#include "src/api-inl.h"
#include "src/heap/heap-write-barrier-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

ACCESSORS(JSWeakFactory, cleanup, Object, kCleanupOffset)
ACCESSORS(JSWeakFactory, active_cells, Object, kActiveCellsOffset)
ACCESSORS(JSWeakFactory, cleared_cells, Object, kClearedCellsOffset)
ACCESSORS(JSWeakFactory, next, Object, kNextOffset)
CAST_ACCESSOR(JSWeakFactory)

ACCESSORS(JSWeakCell, factory, JSWeakFactory, kFactoryOffset)
ACCESSORS(JSWeakCell, target, Object, kTargetOffset)
ACCESSORS(JSWeakCell, next, Object, kNextOffset)
ACCESSORS(JSWeakCell, prev, Object, kPrevOffset)
CAST_ACCESSOR(JSWeakCell)

ACCESSORS(JSWeakFactoryCleanupIterator, factory, JSWeakFactory, kFactoryOffset)
CAST_ACCESSOR(JSWeakFactoryCleanupIterator)

bool JSWeakFactory::NeedsCleanup() const {
  return cleared_cells()->IsJSWeakCell();
}

JSWeakCell* JSWeakFactory::PopClearedCell(Isolate* isolate) {
  JSWeakCell* weak_cell = JSWeakCell::cast(cleared_cells());
  DCHECK(weak_cell->prev()->IsUndefined(isolate));
  set_cleared_cells(weak_cell->next());
  weak_cell->set_next(ReadOnlyRoots(isolate).undefined_value());

  if (cleared_cells()->IsJSWeakCell()) {
    JSWeakCell* cleared_cells_head = JSWeakCell::cast(cleared_cells());
    DCHECK_EQ(cleared_cells_head->prev(), weak_cell);
    cleared_cells_head->set_prev(ReadOnlyRoots(isolate).undefined_value());
  } else {
    DCHECK(cleared_cells()->IsUndefined(isolate));
  }
  return weak_cell;
}

void JSWeakCell::Nullify(
    Isolate* isolate,
    std::function<void(HeapObject*, Object**, HeapObject*)> record_slot) {
  DCHECK(target()->IsJSReceiver());
  set_target(Smi::kZero);

  JSWeakFactory* weak_factory = factory();
  // Remove from the JSWeakCell from the "active_cells" list of its
  // JSWeakFactory and insert it into the "cleared" list.
  if (prev()->IsJSWeakCell()) {
    DCHECK_NE(weak_factory->active_cells(), this);
    JSWeakCell* prev_cell = JSWeakCell::cast(prev());
    prev_cell->set_next(next());
    if (next()->IsHeapObject()) {
      record_slot(prev_cell,
                  HeapObject::RawField(prev_cell, JSWeakCell::kNextOffset),
                  HeapObject::cast(next()));
    }
  } else {
    DCHECK_EQ(weak_factory->active_cells(), this);
    weak_factory->set_active_cells(next());
    if (next()->IsHeapObject()) {
      record_slot(
          weak_factory,
          HeapObject::RawField(weak_factory, JSWeakFactory::kActiveCellsOffset),
          HeapObject::cast(next()));
    }
  }
  if (next()->IsJSWeakCell()) {
    JSWeakCell* next_cell = JSWeakCell::cast(next());
    next_cell->set_prev(prev());
    if (prev()->IsHeapObject()) {
      record_slot(next_cell,
                  HeapObject::RawField(next_cell, JSWeakCell::kPrevOffset),
                  HeapObject::cast(prev()));
    }
  }

  set_prev(ReadOnlyRoots(isolate).undefined_value());
  Object* cleared_head = weak_factory->cleared_cells();
  if (cleared_head->IsJSWeakCell()) {
    JSWeakCell* cleared_head_cell = JSWeakCell::cast(cleared_head);
    cleared_head_cell->set_prev(this);
    record_slot(
        cleared_head_cell,
        HeapObject::RawField(cleared_head_cell, JSWeakCell::kPrevOffset), this);
  }
  set_next(weak_factory->cleared_cells());
  if (next()->IsHeapObject()) {
    record_slot(this, HeapObject::RawField(this, JSWeakCell::kNextOffset),
                HeapObject::cast(next()));
  }
  weak_factory->set_cleared_cells(this);
  record_slot(
      weak_factory,
      HeapObject::RawField(weak_factory, JSWeakFactory::kClearedCellsOffset),
      this);
}

JSWeakFactoryCleanupTask::JSWeakFactoryCleanupTask(Isolate* isolate)
    : isolate_(isolate) {
  Handle<Context> native_context =
      Handle<Context>::cast(isolate->native_context());
  Local<v8::Context> native_context_local = Utils::ToLocal(native_context);
  native_context_.Reset(reinterpret_cast<v8::Isolate*>(isolate),
                        native_context_local);
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_WEAK_REFS_INL_H_
