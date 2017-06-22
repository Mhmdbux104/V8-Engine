// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/code-stub-assembler.h"
#include "src/objects-inl.h"
#include "src/wasm/interpreter/liftoff.h"
#include "src/wasm/wasm-opcodes.h"

using namespace v8::internal;
using namespace v8::internal::wasm;

using Node = compiler::Node;

TF_BUILTIN(StartLiftoffFunction, CodeStubAssembler) {
  Node* side_table = Parameter(StartLiftoffFunctionDescriptor::kSideTable);
  Node* sp = Parameter(StartLiftoffFunctionDescriptor::kSp);
  Node* dispatch_table = ExternalConstant(
      ExternalReference::liftoff_dispatch_table_address(isolate()));
  Node* acc_gp = Int64Constant(0);
  // Node* acc_fp = Float64Constant(0.);
  Node* module_bytes = LoadFixedArrayElement(side_table, Liftoff::kModuleBytes);
  Node* func_offset =
      SmiToWord32(LoadFixedArrayElement(side_table, Liftoff::kFunctionOffset));
  VARIABLE(pc, MachineRepresentation::kTaggedPointer);
  pc.Bind(IntPtrAdd(
      module_bytes,
      IntPtrAdd(func_offset, IntPtrConstant(SeqOneByteString::kHeaderSize -
                                            kHeapObjectTag))));

  // Read local variables.
  VARIABLE(remaining_entries, MachineRepresentation::kWord32);
  VARIABLE(local_ptr, MachineRepresentation::kWord32,
           IntPtrSub(LoadParentFramePointer(), IntPtrConstant(16)));
  Label more_entries(this, {&pc, &local_ptr, &remaining_entries});
  Label start_exec(this);
  // TODO(clemensh): Do proper LEB decoding.
  remaining_entries.Bind(Load(MachineType::Uint8(), pc.value()));
  pc.Bind(IntPtrAdd(pc.value(), IntPtrConstant(1)));
  Branch(remaining_entries.value(), &more_entries, &start_exec);

  BIND(&more_entries);
  // TODO(clemensh): Do proper LEB decoding.
  VARIABLE(count, MachineRepresentation::kWord32,
           Load(MachineType::Uint8(), pc.value()));
  // Node* type =
  //    Load(MachineType::Uint8(), IntPtrAdd(pc.value(), IntPtrConstant(1)));
  pc.Bind(IntPtrAdd(pc.value(), IntPtrConstant(2)));

  // Now initialize the respective region for the locals to 0.
  Label more_count(this, {&local_ptr, &count});
  Label count_zero(this);
  Branch(count.value(), &more_count, &count_zero);

  // TODO(clemensh): Handle float case.
  BIND(&more_count);
  StoreNoWriteBarrier(MachineRepresentation::kWord64, local_ptr.value(),
                      IntPtrConstant(0));
  local_ptr.Bind(IntPtrSub(local_ptr.value(), IntPtrConstant(8)));
  count.Bind(IntPtrSub(count.value(), IntPtrConstant(1)));
  Branch(count.value(), &more_count, &count_zero);

  BIND(&count_zero);
  remaining_entries.Bind(
      IntPtrSub(remaining_entries.value(), IntPtrConstant(1)));
  Branch(remaining_entries.value(), &more_entries, &start_exec);

  BIND(&start_exec);
  Node* opcode = Load(MachineType::Uint8(), pc.value());
  Node* table_offset = IntPtrMul(opcode, IntPtrConstant(kPointerSize));
  Node* handler = Load(MachineType::Pointer(), dispatch_table, table_offset);

  TailCallBytecodeDispatch(LiftoffDispatchDescriptor(isolate()), handler,
                           acc_gp, /* acc_fp, */ pc.value(), sp, dispatch_table,
                           side_table);
}
