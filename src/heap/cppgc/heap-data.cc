// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/heap-data.h"

namespace cppgc {
namespace internal {

HeapData::HeapData()
    : prefinalizer_handler_(std::make_unique<PreFinalizerHandler>()) {}

}  // namespace internal
}  // namespace cppgc
