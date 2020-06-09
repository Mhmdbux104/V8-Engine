// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_HEAP_DATA_H_
#define V8_HEAP_CPPGC_HEAP_DATA_H_

#include "include/cppgc/internal/persistent-node.h"
#include "src/base/macros.h"
#include "src/heap/cppgc/prefinalizer-handler.h"

namespace cppgc {
namespace internal {

// HeapData is holding other subcomponents without implementing an actual
// garbage collection algorithm.
class V8_EXPORT_PRIVATE HeapData final {
 public:
  HeapData();

  PreFinalizerHandler* prefinalizer_handler() {
    return prefinalizer_handler_.get();
  }
  const PreFinalizerHandler* prefinalizer_handler() const {
    return prefinalizer_handler_.get();
  }

  PersistentRegion& GetStrongPersistentRegion() {
    return strong_persistent_region_;
  }
  const PersistentRegion& GetStrongPersistentRegion() const {
    return strong_persistent_region_;
  }
  PersistentRegion& GetWeakPersistentRegion() {
    return weak_persistent_region_;
  }
  const PersistentRegion& GetWeakPersistentRegion() const {
    return weak_persistent_region_;
  }

 private:
  PersistentRegion strong_persistent_region_;
  PersistentRegion weak_persistent_region_;
  std::unique_ptr<PreFinalizerHandler> prefinalizer_handler_;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_HEAP_DATA_H_
