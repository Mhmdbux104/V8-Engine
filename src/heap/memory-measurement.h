// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_MEMORY_MEASUREMENT_H_
#define V8_HEAP_MEMORY_MEASUREMENT_H_

#include <list>
#include <unordered_map>

#include "src/common/globals.h"
#include "src/objects/contexts.h"
#include "src/objects/map.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {

class Heap;
class NativeContextStats;

class V8_EXPORT_PRIVATE MemoryMeasurement {
 public:
  struct Request {
    Handle<JSPromise> promise;
    Handle<WeakFixedArray> contexts;
    std::vector<size_t> sizes;
    size_t shared;
    v8::MeasureMemoryMode mode;
  };
  explicit MemoryMeasurement(Isolate* isolate);
  Handle<JSPromise> EnqueueRequest(std::vector<Handle<NativeContext>> contexts,
                                   v8::MeasureMemoryMode mode);

  std::vector<Address> StartProcessing();
  void FinishProcessing(const NativeContextStats& stats);
  void ReportResults();

 private:
  std::list<Request> received_;
  std::list<Request> processing_;
  std::list<Request> done_;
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

  size_t Get(Address context) const {
    const auto it = size_by_context_.find(context);
    if (it == size_by_context_.end()) return 0;
    return it->second;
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
