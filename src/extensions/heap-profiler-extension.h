// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXTENSIONS_HEAP_PROFILER_EXTENSION_H_
#define V8_EXTENSIONS_HEAP_PROFILER_EXTENSION_H_

#include "include/v8-extension.h"

namespace v8 {

template <typename T>
class FunctionCallbackInfo;

namespace internal {

class HeapProfilerExtension : public v8::Extension {
 public:
  HeapProfilerExtension();

  v8::Local<v8::FunctionTemplate> GetNativeFunctionTemplate(
      v8::Isolate* isolate, v8::Local<v8::String> name) override;

  static void GetHeapSnapshotID(
      const v8::FunctionCallbackInfo<v8::Value>& info);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_EXTENSIONS_HEAP_PROFILER_EXTENSION_H_
