// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/extensions/heap-profiler-extension.h"

#include "include/v8-template.h"
#include "src/api/api-inl.h"
#include "src/base/logging.h"
#include "src/execution/isolate.h"

namespace v8 {
namespace internal {

HeapProfilerExtension::HeapProfilerExtension()
    : v8::Extension("v8/heap-profiler",
                    "native function getHeapSnapshotID();") {}

v8::Local<v8::FunctionTemplate>
HeapProfilerExtension::GetNativeFunctionTemplate(v8::Isolate* isolate,
                                                 v8::Local<v8::String> name) {
  DCHECK_EQ(strcmp(*v8::String::Utf8Value(isolate, name), "getHeapSnapshotID"),
            0);
  return v8::FunctionTemplate::New(isolate,
                                   HeapProfilerExtension::GetHeapSnapshotID);
}

void HeapProfilerExtension::GetHeapSnapshotID(
    const v8::FunctionCallbackInfo<v8::Value>& info) {
  DCHECK(ValidateCallbackInfo(info));
  Local<Value> obj = info[0];
  HeapProfiler* heap_profiler =
      reinterpret_cast<Isolate*>(info.GetIsolate())->heap_profiler();
  SnapshotObjectId result =
      heap_profiler
          ? heap_profiler->GetSnapshotObjectId(Utils::OpenHandle(*obj))
          : v8::HeapProfiler::kUnknownObjectId;
  info.GetReturnValue().Set(result);
}

}  // namespace internal
}  // namespace v8
