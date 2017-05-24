// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/interpreter/setup-liftoff.h"

#include "src/handles-inl.h"
#include "src/objects-inl.h"
#include "src/wasm/interpreter/liftoff-generator.h"
#include "src/wasm/wasm-opcodes.h"

using namespace v8::internal;
using namespace v8::internal::wasm;

// static
void SetupLiftoff::InstallOpcodeHandlers(Liftoff* liftoff) {
  DCHECK(!liftoff->IsDispatchTableInitialized());
  HandleScope scope(liftoff->isolate_);
  Address* dispatch_table = liftoff->dispatch_table_;

// Generate handlers for all opcodes and no accumulator.
#define GENERATE_CODE(name, ...)                                         \
  for (auto variant : {Liftoff::kNoAccumulator, Liftoff::kGpAccumulator, \
                       Liftoff::kFpAccumulator})                         \
    InstallOpcodeHandler(liftoff->isolate_, dispatch_table,              \
                         WasmOpcode::kExpr##name, variant);
  FOREACH_CONTROL_OPCODE(GENERATE_CODE)
  FOREACH_MISC_OPCODE(GENERATE_CODE)
  FOREACH_SIMPLE_OPCODE(GENERATE_CODE)
  FOREACH_STORE_MEM_OPCODE(GENERATE_CODE)
  FOREACH_LOAD_MEM_OPCODE(GENERATE_CODE)
  FOREACH_MISC_MEM_OPCODE(GENERATE_CODE)
  FOREACH_ASMJS_COMPAT_OPCODE(GENERATE_CODE)
#undef GENERATE_CODE

  // Fill unused entries will the illegal builtin.
  for (size_t index = 0; index < Liftoff::kDispatchTableSize; ++index) {
    if (dispatch_table[index] == nullptr) {
      dispatch_table[index] =
          liftoff->isolate_->builtins()->Illegal()->instruction_start();
    }
  }

  // Initialization should have been successful.
  DCHECK(liftoff->IsDispatchTableInitialized());
}

// static
bool SetupLiftoff::ReuseExistingHandler(Address* dispatch_table, uint8_t opcode,
                                        Liftoff::HandlerVariant variant) {
  switch (opcode) {
    case kExprLoop:
    case kExprEnd:
      dispatch_table[Liftoff::GetDispatchTableIndex(opcode, variant)] =
          dispatch_table[Liftoff::GetDispatchTableIndex(kExprBlock, variant)];
      return true;
    // Opcodes that don't touch the stack:
    case kExprBlock:
    case kExprNop:
      if (variant == Liftoff::kNoAccumulator) return false;
      dispatch_table[Liftoff::GetDispatchTableIndex(opcode, variant)] =
          dispatch_table[Liftoff::GetDispatchTableIndex(
              opcode, Liftoff::kNoAccumulator)];
      return true;
    default:
      return false;
  }
}

// static
void SetupLiftoff::InstallOpcodeHandler(Isolate* isolate,
                                        Address* dispatch_table, uint8_t opcode,
                                        Liftoff::HandlerVariant variant) {
  if (!Liftoff::HasOpcodeHandler(opcode, variant)) return;
  if (ReuseExistingHandler(dispatch_table, opcode, variant)) return;

  size_t index = Liftoff::GetDispatchTableIndex(opcode, variant);
  Handle<Code> code =
      GenerateOpcodeHandler(isolate, static_cast<WasmOpcode>(opcode), variant);
  dispatch_table[index] = code->instruction_start();
}
