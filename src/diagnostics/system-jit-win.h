// Copyright 2010 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_DIAGNOSTICS_SYSTEM_JIT_WIN_H_
#define V8_DIAGNOSTICS_SYSTEM_JIT_WIN_H_

#include "include/v8.h"

namespace v8 {
namespace internal {
namespace ETWJITInterface {
void Register(Isolate* isolate);
void Unregister();
bool IsEnabled();
bool IsEnabled(const uint8_t level);
void Callback(const _GUID* srcId, uint32_t providerState, uint8_t level,
              uint64_t matchAnyKeyword, uint64_t allKeyword, void* filter,
              void* context);
void EventHandler(const v8::JitCodeEvent* event);
}  // namespace ETWJITInterface
}  // namespace internal
}  // namespace v8

#endif  // V8_DIAGNOSTICS_SYSTEM_JIT_WIN_H_
