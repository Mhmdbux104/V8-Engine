// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-code-gen-state.h"

#include "src/maglev/maglev-interpreter-frame-state.h"

namespace v8 {
namespace internal {
namespace maglev {

#define __ masm()->

void MaglevCodeGenState::EmitDeopt(
    int deopt_bytecode_position,
    const InterpreterFrameState* checkpoint_state) {
  // TODO(leszeks): Stack check.
  int maglev_frame_size = vreg_slots();

  ASM_CODE_COMMENT_STRING(masm(), "Deoptimize");
  __ RecordComment("Push registers and load accumulator");
  int num_saved_slots = 0;
  // TODO(verwaest): We probably shouldn't be spilling all values that go
  // through deopt :)
  for (int i = 0; i < register_count(); ++i) {
    ValueNode* node = checkpoint_state->get(interpreter::Register(i));
    if (node == nullptr) continue;
    __ Push(ToMemOperand(node->spill_slot()));
    num_saved_slots++;
  }
  ValueNode* accumulator = checkpoint_state->accumulator();
  if (accumulator) {
    __ movq(kInterpreterAccumulatorRegister,
            ToMemOperand(accumulator->spill_slot()));
  }

  __ RecordComment("Load registers from extra pushed slots");
  int slot = 0;
  for (int i = 0; i < register_count(); ++i) {
    ValueNode* node = checkpoint_state->get(interpreter::Register(i));
    if (node == nullptr) continue;
    __ movq(kScratchRegister, MemOperand(rsp, (num_saved_slots - slot++ - 1) *
                                                  kSystemPointerSize));
    __ movq(MemOperand(rbp, InterpreterFrameConstants::kRegisterFileFromFp -
                                i * kSystemPointerSize),
            kScratchRegister);
  }
  DCHECK_EQ(slot, num_saved_slots);

  __ RecordComment("Materialize bytecode array and offset");
  __ Move(MemOperand(rbp, InterpreterFrameConstants::kBytecodeArrayFromFp),
          bytecode().object());
  __ Move(MemOperand(rbp, InterpreterFrameConstants::kBytecodeOffsetFromFp),
          Smi::FromInt(deopt_bytecode_position +
                       (BytecodeArray::kHeaderSize - kHeapObjectTag)));

  // Reset rsp to bytecode sized frame.
  __ addq(rsp, Immediate((maglev_frame_size + num_saved_slots -
                          (2 + register_count())) *
                         kSystemPointerSize));
  __ TailCallBuiltin(Builtin::kBaselineOrInterpreterEnterAtBytecode);
}

}  // namespace maglev
}  // namespace internal
}  // namespace v8
