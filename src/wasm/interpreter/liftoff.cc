// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/interpreter/liftoff.h"

#include <fstream>
#include <memory>

#include "src/codegen.h"
#include "src/compilation-info.h"
#include "src/compiler.h"
#include "src/counters.h"
#include "src/interpreter/bytecode-generator.h"
#include "src/interpreter/bytecodes.h"
#include "src/log.h"
#include "src/objects.h"
#include "src/setup-isolate.h"

using namespace v8::internal;
using namespace v8::internal::wasm;

// Define static constexpr arrays, for correct linkage.
constexpr int Liftoff::kHandlerTableOffset[Liftoff::kNumVariants];
constexpr const char* Liftoff::kVariantName[Liftoff::kNumVariants];

Code* Liftoff::GetOpcodeHandler(WasmOpcode opcode,
                                Liftoff::HandlerVariant variant) {
  DCHECK(IsDispatchTableInitialized());
  Address code_entry = dispatch_table_[GetDispatchTableIndex(opcode, variant)];
  return Code::GetCodeFromTargetAddress(code_entry);
}

// static
bool Liftoff::HasOpcodeHandler(uint8_t opcode, HandlerVariant variant) {
  switch (opcode) {
    case kExprBrIf:
    case kExprBr:
    case kExprI32Const:
    case kExprI32Add:
    case kExprI32Sub:
    case kExprI32Eqz:
    case kExprReturn:
    case kExprGetLocal:
    case kExprSetLocal:
    case kExprBlock:
    case kExprLoop:
    case kExprEnd:
    case kExprNop:
      return variant == HandlerVariant::kNoAccumulator ||
             variant == HandlerVariant::kGpAccumulator;
    default:
      return false;
  }
}

// static
bool Liftoff::GetOpcodeHandlerName(WasmOpcode opcode,
                                   Liftoff::HandlerVariant variant,
                                   Vector<char> dst) {
  int written = SNPrintF(dst, "%s-%s", WasmOpcodes::OpcodeName(opcode),
                         Liftoff::kVariantName[variant]);
  DCHECK_IMPLIES(written >= 0, written <= dst.length());
  return written >= 0;
}

void Liftoff::IterateDispatchTable(RootVisitor* v) {
  for (Address& code_entry : dispatch_table_) {
    Object* code = code_entry == nullptr
                       ? nullptr
                       : Code::GetCodeFromTargetAddress(code_entry);
    Object* old_code = code;
    v->VisitRootPointer(Root::kDispatchTable, &code);
    if (code != old_code) {
      code_entry = reinterpret_cast<Code*>(code)->entry();
    }
  }
}
