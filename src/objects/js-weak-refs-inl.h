// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_WEAK_REFS_INL_H_
#define V8_OBJECTS_JS_WEAK_REFS_INL_H_

#include "src/objects/js-weak-refs.h"

#include "src/api-inl.h"
#include "src/heap/heap-write-barrier-inl.h"
#include "src/objects/microtask-inl.h"
#include "src/objects/smi-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

OBJECT_CONSTRUCTORS_IMPL(WeakCell, HeapObject)
OBJECT_CONSTRUCTORS_IMPL(JSWeakRef, JSObject)
OBJECT_CONSTRUCTORS_IMPL(JSFinalizationGroup, JSObject)
OBJECT_CONSTRUCTORS_IMPL(JSFinalizationGroupCleanupIterator, JSObject)
OBJECT_CONSTRUCTORS_IMPL(FinalizationGroupCleanupJobTask, Microtask)

ACCESSORS(JSFinalizationGroup, native_context, NativeContext, kNativeContextOffset)
ACCESSORS(JSFinalizationGroup, cleanup, Object, kCleanupOffset)
ACCESSORS(JSFinalizationGroup, active_cells, Object, kActiveCellsOffset)
ACCESSORS(JSFinalizationGroup, cleared_cells, Object, kClearedCellsOffset)
SMI_ACCESSORS(JSFinalizationGroup, flags, kFlagsOffset)
ACCESSORS(JSFinalizationGroup, next, Object, kNextOffset)
CAST_ACCESSOR(JSFinalizationGroup)

ACCESSORS(WeakCell, finalization_group, Object, kFinalizationGroupOffset)
ACCESSORS(WeakCell, target, Object, kTargetOffset)
ACCESSORS(WeakCell, holdings, Object, kHoldingsOffset)
ACCESSORS(WeakCell, next, Object, kNextOffset)
ACCESSORS(WeakCell, prev, Object, kPrevOffset)
ACCESSORS(WeakCell, key_list_next, Object, kKeyListNextOffset)
ACCESSORS(WeakCell, key_list_prev, Object, kKeyListPrevOffset)
CAST_ACCESSOR(WeakCell)

CAST_ACCESSOR(JSWeakRef)
ACCESSORS(JSWeakRef, target, Object, kTargetOffset)

ACCESSORS(JSFinalizationGroupCleanupIterator, finalization_group, JSFinalizationGroup, kFinalizationGroupOffset)
CAST_ACCESSOR(JSFinalizationGroupCleanupIterator)

ACCESSORS(FinalizationGroupCleanupJobTask, finalization_group, JSFinalizationGroup, kFinalizationGroupOffset)
CAST_ACCESSOR(FinalizationGroupCleanupJobTask)

void JSFinalizationGroup::Register(Handle<JSFinalizationGroup> finalization_group, Handle<JSReceiver> target, Handle<Object> holdings, Handle<Object> key, Isolate* isolate) {
  Handle<WeakCell> weak_cell = isolate->factory()->NewWeakCell();

  weak_cell->set_target(*target);
  weak_cell->set_holdings(*holdings);

  // Add to active_cells.
  weak_cell->set_next(finalization_group->active_cells());
  if (finalization_group->active_cells()->IsWeakCell()) {
    WeakCell::cast(finalization_group->active_cells())->set_prev(*weak_cell);
  }
  finalization_group->set_active_cells(*weak_cell);

  if (!key->IsUndefined(isolate)) {
    // if (key_map()->IsUndefined(isolate)) {
    //   Handle<HashMap> key_map = ...;
    //   set_key_map(key_map);
    // }
    // if (key_map->HasKey(key)) {
    //   existing_weak_cell->set_key_list_prev(weak_ell);
    //   weak_cell->set_key_list_next(existing_weak_cell);
    // }
    // key_map->SetKey(key, weak_cell);
  }
}

void JSFinalizationGroup::Unregister(Handle<JSFinalizationGroup> finalization_group, Handle<Object> key, Isolate* isolate) {
  // Iterate through the doubly linked list of WeakCells associated with the
  // key. Each WeakCell might be in the "active_cells" or "cleared_cells" list of its
  // FinalizationGroup; if so, remove it from there.
  // if (key_map->HasKey(key)) {
  //   WeakCell weak_cell = key_map->Get(key);
  //   while (weak_cell->IsUndefined(isolate)) {
  //     weak_cell = weak_cell->key_list_next();
  //   }
  //   key_map->Remove(key); // FIXME: remember to remove keys if they become empty!
  // }
}

bool JSFinalizationGroup::NeedsCleanup() const {
  return cleared_cells()->IsWeakCell();
}

bool JSFinalizationGroup::scheduled_for_cleanup() const {
  return ScheduledForCleanupField::decode(flags());
}

void JSFinalizationGroup::set_scheduled_for_cleanup(bool scheduled_for_cleanup) {
  set_flags(ScheduledForCleanupField::update(flags(), scheduled_for_cleanup));
}

WeakCell JSFinalizationGroup::PopClearedCell(Isolate* isolate) {
  WeakCell weak_cell = WeakCell::cast(cleared_cells());
  DCHECK(weak_cell->prev()->IsUndefined(isolate));
  set_cleared_cells(weak_cell->next());
  weak_cell->set_next(ReadOnlyRoots(isolate).undefined_value());

  if (cleared_cells()->IsWeakCell()) {
    WeakCell cleared_cells_head = WeakCell::cast(cleared_cells());
    DCHECK_EQ(cleared_cells_head->prev(), weak_cell);
    cleared_cells_head->set_prev(ReadOnlyRoots(isolate).undefined_value());
  } else {
    DCHECK(cleared_cells()->IsUndefined(isolate));
  }
  return weak_cell;
}

void WeakCell::Nullify(
    Isolate* isolate,
    std::function<void(HeapObject object, ObjectSlot slot, Object target)>
        gc_notify_updated_slot) {
  DCHECK(target()->IsJSReceiver());
  set_target(ReadOnlyRoots(isolate).undefined_value());

  JSFinalizationGroup fg = JSFinalizationGroup::cast(finalization_group());
  // Remove from the WeakCell from the "active_cells" list of its
  // JSFinalizationGroup and insert it into the "cleared" list.
  if (prev()->IsWeakCell()) {
    DCHECK_NE(fg->active_cells(), *this);
    WeakCell prev_cell = WeakCell::cast(prev());
    prev_cell->set_next(next());
    gc_notify_updated_slot(prev_cell,
                           prev_cell.RawField(WeakCell::kNextOffset), next());
  } else {
    DCHECK_EQ(fg->active_cells(), *this);
    fg->set_active_cells(next());
    gc_notify_updated_slot(
        fg, fg.RawField(JSFinalizationGroup::kActiveCellsOffset),
        next());
  }
  if (next()->IsWeakCell()) {
    WeakCell next_cell = WeakCell::cast(next());
    next_cell->set_prev(prev());
    gc_notify_updated_slot(next_cell,
                           next_cell.RawField(WeakCell::kPrevOffset), prev());
  }

  set_prev(ReadOnlyRoots(isolate).undefined_value());
  Object cleared_head = fg->cleared_cells();
  if (cleared_head->IsWeakCell()) {
    WeakCell cleared_head_cell = WeakCell::cast(cleared_head);
    cleared_head_cell->set_prev(*this);
    gc_notify_updated_slot(cleared_head_cell,
                           cleared_head_cell.RawField(WeakCell::kPrevOffset),
                           *this);
  }
  set_next(fg->cleared_cells());
  gc_notify_updated_slot(*this, RawField(WeakCell::kNextOffset), next());
  fg->set_cleared_cells(*this);
  gc_notify_updated_slot(
      fg, fg.RawField(JSFinalizationGroup::kClearedCellsOffset),
      *this);
}

// FIXME: the iterator needs to remove keys from the key based hash map!

void WeakCell::Unlink(Isolate* isolate) {
  // Unlink the WeakCell from the list it's in (if any). The WeakCell can be in
  // its JSFinalizationGroup's active_cells list, cleared_cells list or neither
  // (if it has been already taken out).

  DCHECK(target()->IsUndefined() || target()->IsJSReceiver());
  set_target(ReadOnlyRoots(isolate).undefined_value());

  JSFinalizationGroup fg = JSFinalizationGroup::cast(finalization_group());
  if (fg->active_cells() == *this) {
    DCHECK(prev()->IsUndefined(isolate));
    fg->set_active_cells(next());
  } else if (fg->cleared_cells() == *this) {
    DCHECK(!prev()->IsWeakCell());
    fg->set_cleared_cells(next());
  } else if (prev()->IsWeakCell()) {
    WeakCell prev_cell = WeakCell::cast(prev());
    prev_cell->set_next(next());
  }
  if (next()->IsWeakCell()) {
    WeakCell next_cell = WeakCell::cast(next());
    next_cell->set_prev(prev());
  }
  set_prev(ReadOnlyRoots(isolate).undefined_value());
  set_next(ReadOnlyRoots(isolate).undefined_value());

  set_holdings(ReadOnlyRoots(isolate).undefined_value());
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_WEAK_REFS_INL_H_
