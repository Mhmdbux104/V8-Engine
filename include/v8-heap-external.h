// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_HEAP_EXTERNAL_H_
#define INCLUDE_V8_HEAP_EXTERNAL_H_

#include "v8-sandbox.h"  // NOLINT(build/include_directory)
#include "v8-value.h"    // NOLINT(build/include_directory)
#include "v8config.h"    // NOLINT(build/include_directory)

namespace v8 {

class Isolate;

/**
 * A JavaScript value that wraps an on-heap C++ void*. This type of value is
 * mainly used to associate C++ data structures which aren't exposed to
 * JavaScript with JavaScript objects.
 */
class V8_EXPORT HeapExternal : public Value {
 public:
  static Local<HeapExternal> New(Isolate* isolate, void* value,
                                 CppHeapPointerTag tag);
  V8_INLINE static HeapExternal* Cast(Value* value) {
#ifdef V8_ENABLE_CHECKS
    CheckCast(value);
#endif
    return static_cast<HeapExternal*>(value);
  }

  void* Value(Isolate*, CppHeapPointerTagRange tag_range) const;

 private:
  static void CheckCast(v8::Value* obj);
};

}  // namespace v8

#endif  // INCLUDE_V8_HEAP_EXTERNAL_H_
