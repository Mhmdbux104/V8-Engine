// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_GDB_SERVER_WASM_MODULE_DEBUG_H_
#define V8_WASM_GDB_SERVER_WASM_MODULE_DEBUG_H_

#include "src/debug/debug.h"
#include "src/wasm/gdb-server/gdb-remote-util.h"

namespace v8 {
namespace internal {
namespace wasm {

class WasmValue;

namespace gdb_server {

// Represents the interface to access the Wasm engine state for a given module.
// For the moment it only works with interpreted functions, in the future it
// could be extended to also support Liftoff.
class WasmModuleDebug {
 public:
  WasmModuleDebug(v8::Isolate* isolate, Local<debug::WasmScript> script);

  std::string GetModuleName() const;
  i::Isolate* GetIsolate() const {
    return reinterpret_cast<i::Isolate*>(isolate_);
  }

  // Gets the value of the {index}th global value.
  bool GetWasmGlobal(uint32_t index, uint64_t* value);

  // Gets the value of the {index}th local value in the {frame_index}th stack
  // frame.
  bool GetWasmLocal(uint32_t interpreter_frame_index, uint32_t index,
                    uint64_t* value);

  // Reads {size} bytes, starting from {offset}, from the Memory instance
  // associated to this module.
  // Returns the number of byte copied to {buffer}, or 0 is case of error.
  // Note: only one Memory for Module is currently supported.
  uint32_t GetWasmMemory(uint32_t offset, uint8_t* buffer, uint32_t size);

  // Gets {size} bytes, starting from {offset}, from the Code space of this
  // module.
  // Returns the number of byte copied to {buffer}, or 0 is case of error.
  uint32_t GetWasmModuleBytes(wasm_addr_t wasm_addr, uint8_t* buffer,
                              uint32_t size);

  // Inserts a breakpoint at the offset {offset} of this module.
  // Returns {true} if the breakpoint was successfully added.
  bool AddBreakpoint(uint32_t offset, int* breakpoint_id);

  // Removes a breakpoint at the offset {offset} of the this module.
  // Returns {true} if the breakpoint could not be found or could not be
  // successfully removed.
  bool RemoveBreakpoint(uint32_t offset, int breakpoint_id);

 private:
  // Given a Wasm module id, retrieves the corresponding debugging WasmInstance
  // object.
  //
  // Note that currently Wasm debugging assumes that there is a single instance
  // per module.
  // TODO(paolosev): Add support for multiple modules per module!
  Handle<WasmInstanceObject> GetWasmInstance();

  // Converts a WasmValue into a 64 bit unsigned number.
  static bool WasmValueToUint64(const wasm::WasmValue& wasm_value,
                                uint64_t* value);

  v8::Isolate* isolate_;
  Global<debug::WasmScript> wasm_script_;
};

}  // namespace gdb_server
}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_GDB_SERVER_WASM_MODULE_DEBUG_H_
