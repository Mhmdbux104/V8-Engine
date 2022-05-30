// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_SIDETABLE_H_
#define V8_COMPILER_TURBOSHAFT_SIDETABLE_H_

#include <algorithm>
#include <iterator>
#include <limits>
#include <memory>
#include <type_traits>

#include "src/base/iterator.h"
#include "src/base/small-vector.h"
#include "src/base/vector.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

template <class T>
class GrowingSidetable {
 public:
  explicit GrowingSidetable(Zone* zone) : table_(zone) {}

  T& operator[](OpIndex op) {
    size_t i = op.id();
    if (V8_UNLIKELY(i >= table_.size())) {
      table_.resize(i + i / 2 + 32);
    }
    return table_[i];
  }

  const T& operator[](OpIndex op) const {
    size_t i = op.id();
    if (V8_UNLIKELY(i >= table_.size())) {
      table_.resize(i + i / 2 + 32);
    }
    return table_[i];
  }

  void Reset() { table_.clear(); }

  bool empty() { return table_.empty(); }

 private:
  mutable ZoneVector<T> table_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_SIDETABLE_H_
