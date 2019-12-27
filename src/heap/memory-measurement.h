// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MEMORY_MEASUREMENT_H_
#define V8_HEAP_MEMORY_MEASUREMENT_H_

#include <unordered_map>

#include "src/common/globals.h"
#include "src/objects/contexts.h"
#include "src/objects/map.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {

class Heap;

class V8_EXPORT_PRIVATE MemoryMeasurement {
 public:
  explicit MemoryMeasurement(Isolate* isolate);
  Handle<JSPromise> EnqueueRequest(Handle<NativeContext> context,
                                   v8::MeasureMemoryMode mode);
 private:
  Isolate* isolate_;
};

class V8_EXPORT_PRIVATE NativeContextInferrer {
 public:
  V8_INLINE bool Infer(Map map, HeapObject object, Address* native_context);

 private:
  bool InferForJSFunction(Map map, JSFunction function,
                          Address* native_context);
  bool InferForJSObject(Map map, JSObject object, Address* native_context);
};

class V8_EXPORT_PRIVATE NativeContextStats {
 public:
  void IncrementSize(Address context, size_t size) {
    size_by_context_[context] += size;
  }
  void Clear();
  void Merge(const NativeContextStats& other);
  void Print();

 private:
  std::unordered_map<Address, size_t> size_by_context_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_MEMORY_MEASUREMENT_H_
