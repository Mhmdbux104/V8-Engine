// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_API_API_NATIVES_INL_H_
#define V8_API_API_NATIVES_INL_H_

#include "src/api/api-natives.h"
#include "src/execution/isolate.h"
#include "src/objects/templates-inl.h"

namespace v8::internal {

// static
MaybeHandle<JSObject> ApiNatives::TryInstantiateObjectFromCache(
    Isolate* isolate, DirectHandle<NativeContext> native_context,
    Handle<ObjectTemplateInfo> info) {
  Handle<JSObject> result;
  if (info->should_cache() && info->is_cached() &&
      TemplateInfo::ProbeInstantiationsCache<JSObject>(
          isolate, native_context, info->serial_number(),
          TemplateInfo::CachingMode::kLimited)
          .ToHandle(&result)) {
    return isolate->factory()->CopyJSObject(result);
  }
  return {};
}

}  // namespace v8::internal

#endif  // V8_API_API_NATIVES_INL_H_
