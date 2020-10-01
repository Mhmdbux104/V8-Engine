// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_JS_H_
#define V8_WASM_WASM_JS_H_

#include "src/common/globals.h"
#include "src/handles/maybe-handles.h"
#include "src/objects/js-collection.h"
#include "src/objects/property-details.h"

namespace v8 {
namespace internal {

namespace wasm {
class StreamingDecoder;
}  // namespace wasm

// Exposes a WebAssembly API to JavaScript through the V8 API.
class WasmJs {
 public:
  V8_EXPORT_PRIVATE static void Install(Isolate* isolate,
                                        bool exposed_on_global_object);

  using GetCallback = MaybeHandle<Object> (*)(Isolate* isolate,
                                              StackFrameId frame_id, int index);
  using HasCallback = bool (*)(Isolate* isolate, StackFrameId frame_id,
                               int index);

  static Handle<JSMap> GetNameTable(Isolate* isolate,
                                    const std::vector<Handle<String>>& names);

  static Handle<JSProxy> InstallLazyPropertyProxy(
      Isolate* isolate, StackFrameId frame_id, Handle<JSMap> names,
      WasmJs::GetCallback get_callback, WasmJs::HasCallback has_callback);

  static Handle<JSProxy> InstallLazyPropertyProxy(
      Isolate* isolate, StackFrameId frame_id,
      const std::vector<Handle<Object>>& objects);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_JS_H_
