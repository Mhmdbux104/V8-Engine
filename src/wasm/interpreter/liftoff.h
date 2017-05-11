// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_LIFTOFF_LIFTOFF_H_
#define V8_WASM_LIFTOFF_LIFTOFF_H_

#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {

class Isolate;
class RootVisitor;
class SetupIsolateDelegate;

namespace wasm {

class Liftoff {
 public:
  enum HandlerVariant { kNoAccumulator, kGpAccumulator, kFpAccumulator };
  static constexpr int kNumVariants = kFpAccumulator + 1;
  static constexpr int kHandlerTableOffset[kNumVariants] = {0, 256, 512};
  static constexpr int kDispatchTableSize = kNumVariants * 256;
  static constexpr const char* kVariantName[kNumVariants] = {"noAcc", "gpAcc",
                                                             "fpAcc"};
  enum SideTableEntries {
    kModuleBytes,
    kControlTransferTable,
    kFunctionOffset,
    kStackSize,
    kInstance,
    kContext
  };
  static constexpr int kNumSideTableEntries = kContext + 1;

  enum ControlTransferTableEntries { kPc, kPcDelta, kPopCount, kTargetArity };
  static constexpr int kNumControlTransferTableEntries = kTargetArity + 1;

  explicit Liftoff(Isolate* isolate) : isolate_(isolate) {}

  // Return opcode handler for |opcode|.
  Code* GetOpcodeHandler(wasm::WasmOpcode opcode, HandlerVariant variant);

  // Check whether a handler for the given |opcode| and the given |variant| is
  // needed.
  static bool HasOpcodeHandler(uint8_t opcode, HandlerVariant);

  static int GetDispatchTableIndex(uint8_t opcode, HandlerVariant variant) {
    return kHandlerTableOffset[variant] + opcode;
  }

  static bool GetOpcodeHandlerName(wasm::WasmOpcode opcode,
                                   HandlerVariant variant, Vector<char> dst);

  // GC support.
  void IterateDispatchTable(RootVisitor*);

  Address dispatch_table_address() {
    return reinterpret_cast<Address>(&dispatch_table_[0]);
  }

 private:
  friend class SetupLiftoff;
  friend class v8::internal::SetupIsolateDelegate;

  bool IsDispatchTableInitialized() { return dispatch_table_[0] != nullptr; }

  Isolate* isolate_;
  Address dispatch_table_[kNumVariants * 256] = {0};

  DISALLOW_COPY_AND_ASSIGN(Liftoff);
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_LIFTOFF_LIFTOFF_H_
