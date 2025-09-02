// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_JS_WEAK_REFS_REMEMBERED_SET_H_
#define V8_HEAP_JS_WEAK_REFS_REMEMBERED_SET_H_

#include <unordered_set>

#include "src/common/globals.h"
#include "src/objects/objects.h"
#include "src/objects/tagged.h"

namespace v8 {
namespace internal {

class JSWeakRef;
class WeakCell;

// A remembered set that contains JSWeakRefs/WeakCells that are hosted in the
// old generation and point to objects in the young generation. The set is
// maintained by the write barrier and processed by the garbage collector. More
// specifically, the young generation garbage collector (scavenger) uses this
// set to keep targets alive.
class V8_EXPORT_PRIVATE JSWeakRefsRememberedSet final {
 public:
  using JSWeakRefSet = std::unordered_set<Tagged<JSWeakRef>, Object::Hasher>;
  using WeakCellSet = std::unordered_set<Tagged<WeakCell>, Object::Hasher>;

  JSWeakRefsRememberedSet() = default;

  // Records a JSWeakRef that is hosted in the old generation and points to an
  // object in the new generation.
  void RecordJSWeakRef(Tagged<JSWeakRef> weak_ref);

  // Records a WeakCell that is hosted in the old generation and points to an
  // object in the new generation.
  void RecordWeakCell(Tagged<WeakCell> weak_cell);

  // Iterates all JSWeakRef slots in the set and passes them to the given
  // callback. The callback is of type `void(Tagged<JSWeakRef> weak_ref)`.
  template <typename Callback>
  void IterateJSWeakRefs(Callback callback) {
    for (Tagged<JSWeakRef> weak_ref : js_weak_refs_) {
      callback(weak_ref);
    }
  }

  // Iterates all WeakCell slots in the set and passes them to the given
  // callback. The callback is of type `void(Tagged<WeakCell> weak_cell)`.
  template <typename Callback>
  void IterateWeakCells(Callback callback) {
    for (Tagged<WeakCell> weak_cell : weak_cells_) {
      callback(weak_cell);
    }
  }

  // Clears the remembered set.
  void Clear();

  // Replaces the remembered set with the given one.
  void SetJSWeakRefs(JSWeakRefSet& other);
  void SetWeakCells(WeakCellSet& other);

 private:
  JSWeakRefSet js_weak_refs_;
  WeakCellSet weak_cells_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_JS_WEAK_REFS_REMEMBERED_SET_H_
