// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_CPPGC_H_
#define INCLUDE_V8_CPPGC_H_

#include "cppgc/heap.h"
#include "v8config.h"  // NOLINT(build/include_directory)

namespace v8 {

/**
 * C++ heap that is integrated with V8 to enable unified heap garbage
 * collections where the object graph can span across JavaScript and C++.
 *
 * TODO(chromium:1056170).
 */
class V8_EXPORT CppHeap final : protected cppgc::Heap {
 public:
};

/**
 * Visitor to provide to the Trace() method for types inheriting from
 * GarbageCollected and friends.
 *
 * TODO(chromium:1056170).
 */
class JSVisitor {};

/**
 * Traced reference with copy and move semantics.
 *
 * TODO(chromium:1056170).
 */
class JSMember {};

}  // namespace v8

#endif  // INCLUDE_V8_CPPGC_H_
