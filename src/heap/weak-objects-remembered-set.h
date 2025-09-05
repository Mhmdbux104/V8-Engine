// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_WEAK_OBJECTS_REMEMBERED_SET_H_
#define V8_HEAP_WEAK_OBJECTS_REMEMBERED_SET_H_

#include <vector>

#include "src/base/platform/mutex.h"
#include "src/objects/js-weak-refs.h"

namespace v8::internal {

// Stores ephemeron entries where the EphemeronHashTable is in old-space,
// and the key of the entry is in new-space. Such keys do not appear in the
// usual OLD_TO_NEW remembered set. The remembered set is used to avoid
// strongifying keys in such hash tables in young generation garbage
// collections.
class WeakObjectsRememberedSet final {
  template <typename T>
  class RememberedSetImpl {
   public:
    using Objects = std::vector<Tagged<T>>;

    void Record(Tagged<T> object) {
      base::MutexGuard guard(&mutex_);
      objects_.push_back(object);
    }

    void Clear() { objects_.clear(); }

    void Merge(Objects other_objects) {
      objects_.insert(objects_.end(), other_objects.begin(),
                      other_objects.end());
    }

    Objects& objects() { return objects_; }

   private:
    base::Mutex mutex_;
    Objects objects_;
  };

  using JSWeakRefsRememberedSet = RememberedSetImpl<JSWeakRef>;
  using WeakCellsRememberedSet = RememberedSetImpl<WeakCell>;

 public:
  using JSWeakRefs = JSWeakRefsRememberedSet::Objects;
  using WeakCells = WeakCellsRememberedSet::Objects;

  void RecordJSWeakRef(Tagged<JSWeakRef> object) {
    js_weak_refs_.Record(object);
  }
  void RecordWeakCell(Tagged<WeakCell> object) { weak_cells_.Record(object); }

  void Clear() {
    js_weak_refs_.Clear();
    weak_cells_.Clear();
  }

  void Merge(JSWeakRefs other_js_weak_refs, WeakCells other_weak_cells) {
    js_weak_refs_.Merge(other_js_weak_refs);
    weak_cells_.Merge(other_weak_cells);
  }

  std::vector<Tagged<JSWeakRef>>& js_weak_refs() {
    return js_weak_refs_.objects();
  }
  std::vector<Tagged<WeakCell>>& weak_cells() { return weak_cells_.objects(); }

 private:
  JSWeakRefsRememberedSet js_weak_refs_;
  RememberedSetImpl<WeakCell> weak_cells_;
};

}  // namespace v8::internal

#endif  // V8_HEAP_WEAK_OBJECTS_REMEMBERED_SET_H_
