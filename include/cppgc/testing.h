// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_TESTING_H_
#define INCLUDE_CPPGC_TESTING_H_

#include "cppgc/heap.h"
#include "v8config.h"  // NOLINT(build/include_directory)

namespace cppgc {
namespace testing {

class V8_EXPORT Heap final {
 public:
  enum class StackState {
    kEmpty,
    kNonEmpty,
  };

  explicit Heap(std::shared_ptr<cppgc::Heap>);

  void CollectGarbage(StackState);

 private:
  std::shared_ptr<cppgc::Heap> heap_;
};

}  // namespace testing
}  // namespace cppgc

#endif  // INCLUDE_CPPGC_TESTING_H_
