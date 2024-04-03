// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#ifndef V8_WASM_WASM_MANAGED_TAGS_H_
#define V8_WASM_WASM_MANAGED_TAGS_H_

#include "src/objects/managed.h"

namespace wasm {
struct FuncData;
struct ManagedData;
}  // namespace wasm

namespace v8 {
class WasmStreaming;

namespace internal {

namespace wasm {
class NativeModule;
class StackMemory;
}  // namespace wasm

// Association of ExternalPointerTags to Wasm-related C++ types referenced via
// a Managed.
#define WASM_EXTERNAL_POINTER_TAG_LIST(V)       \
  V(::v8::WasmStreaming, kWasmWasmStreamingTag) \
  V(::wasm::FuncData, kWasmFuncDataTag)         \
  V(::wasm::ManagedData, kWasmManagedDataTag)   \
  V(wasm::NativeModule, kWasmNativeModuleTag)   \
  V(wasm::StackMemory, kWasmStackMemoryTag)
WASM_EXTERNAL_POINTER_TAG_LIST(ASSIGN_EXTERNAL_POINTER_TAG_FOR_MANAGED)
#undef WASM_EXTERNAL_POINTER_TAG_LIST

}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_MANAGED_TAGS_H_
