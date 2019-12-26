// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MEMORY_MEASUREMENT_H_
#define V8_HEAP_MEMORY_MEASUREMENT_H_

#include "src/common/globals.h"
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
  bool Infer(Map map, HeapObject object, Address* native_context) {
    switch (map.visitor_id()) {
      case kVisitContext:
        *native_context = Context::cast(object)->native_context();
        return true;
      case kVisitNativeContext:
        *native_context = object.ptr();
        return true;
      case kVisitJSFunction:
        return InferForJSFunction(map, JSFunction::cast(object),
                                  native_context);
      case kVisitJSApiObject:
      case kVisitJSArrayBuffer:
      case kVisitJSObject:
      case kVisitJSObjectFast:
      case kVisitJSTypedArray:
      case kVisitJSWeakCollection:
        return InferForJSObject(map, JSObject::cast(object), native_context);
      default:
        return false;
    }
  }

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
