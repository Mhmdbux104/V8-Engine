// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_LIFTOFF_SETUP_LIFTOFF_H_
#define V8_WASM_LIFTOFF_SETUP_LIFTOFF_H_

#include "src/wasm/interpreter/liftoff.h"

namespace v8 {
namespace internal {
namespace wasm {

class SetupLiftoff {
 public:
  static void InstallOpcodeHandlers(Liftoff* liftoff);

 private:
  // In the case of bytecodes that share handler implementations, copy the code
  // into the bytecode's dispatcher table entry and return true.
  static bool ReuseExistingHandler(Address* dispatch_table, uint8_t opcode,
                                   Liftoff::HandlerVariant variant);

  // Generates handler for given |opcode| and |variant| and installs it into the
  // |dispatch_table|.
  static void InstallOpcodeHandler(Isolate* isolate, Address* dispatch_table,
                                   uint8_t opcode,
                                   Liftoff::HandlerVariant variant);
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_LIFTOFF_SETUP_LIFTOFF_H_
