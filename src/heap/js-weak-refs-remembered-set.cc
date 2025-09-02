// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/js-weak-refs-remembered-set.h"

#include "src/heap/heap-inl.h"
#include "src/objects/js-weak-refs.h"
#include "src/objects/slots.h"

namespace v8 {
namespace internal {

void JSWeakRefsRememberedSet::RecordJSWeakRef(Tagged<JSWeakRef> weak_ref) {
  js_weak_refs_.insert(weak_ref);
}

void JSWeakRefsRememberedSet::RecordWeakCell(Tagged<WeakCell> weak_cell) {
  weak_cells_.insert(weak_cell);
}

void JSWeakRefsRememberedSet::Clear() {
  js_weak_refs_.clear();
  weak_cells_.clear();
}

void JSWeakRefsRememberedSet::SetJSWeakRefs(JSWeakRefSet& other) {
  js_weak_refs_.swap(other);
}

void JSWeakRefsRememberedSet::SetWeakCells(WeakCellSet& other) {
  weak_cells_.swap(other);
}

}  // namespace internal
}  // namespace v8
