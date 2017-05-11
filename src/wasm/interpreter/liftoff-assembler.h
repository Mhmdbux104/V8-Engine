// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_LIFTOFF_ASSEMBLER_H_
#define V8_WASM_LIFTOFF_ASSEMBLER_H_

#include "src/allocation.h"
#include "src/builtins/builtins.h"
#include "src/code-stub-assembler.h"
#include "src/frames.h"
#include "src/globals.h"
#include "src/runtime/runtime.h"
#include "src/wasm/interpreter/liftoff.h"
#include "src/wasm/wasm-opcodes.h"

namespace v8 {
namespace internal {
namespace wasm {

class V8_EXPORT_PRIVATE LiftoffAssembler : public CodeStubAssembler {
 public:
  LiftoffAssembler(compiler::CodeAssemblerState* state, WasmOpcode opcode,
                   Liftoff::HandlerVariant variant);
  ~LiftoffAssembler();

  // We store all values in 8 byte on the stack and in the locals region.
  static constexpr int kStackValueSize = 8;

  // Dispatch to the next instruction (skip {opcode_length} bytes and
  // {num_var_ints} LEB encoded integers).
  void Dispatch(int opcode_length, int num_var_ints = 0);

  // Abort with the given bailout reason.
  void Abort(BailoutReason bailout_reason);
  void AbortIfWordNotEqual(compiler::Node* lhs, compiler::Node* rhs,
                           BailoutReason bailout_reason);

  // Returns the current pc (pointer to the current opcode).
  compiler::Node* Pc();

  // Pop a value off the value stack.
  compiler::Node* Pop(ValueType type);

  // Push a value to the value stack.
  void Push(compiler::Node*, ValueType type);

  // Execute a break at the given pc.
  void TransferControl(compiler::Node* pc);

  // Advances the current pc by delta bytes.
  void Advance(int delta);
  void Advance(compiler::Node* delta);

  // Read one var{u,}int32 starting at current pc. Modifies current pc.
  compiler::Node* ReadVarInt32();
  compiler::Node* ReadVarUint32();

  Liftoff::HandlerVariant current_variant();

  void FlushAccumulator() { DoFlushAccumulator(true); }

 private:
  struct ControlTransferInfo {
    compiler::Node* pc_delta;
    compiler::Node* pop_count;
    compiler::Node* target_arity;
  };

  void CallPrologue();
  void CallEpilogue();

  // Traces execution of the current opcode.
  void TraceOpcode(Runtime::FunctionId function_id);

  // Skip over one varint, return increased pc.
  compiler::Node* SkipVarInt(compiler::Node* pc);

  // Adapt the stack by popping the top {arity} values, then popping and
  // discarding {pop_count} values, then pushing back {arity} values.
  // before: ---------| pop_count | arity |
  // after:  ---------| arity |
  void DoStackTransfer(compiler::Node* pop_count, compiler::Node* arity);

  compiler::Node* GetContext();

  // Load the control transfer info for the current pc.
  ControlTransferInfo GetControlTransferInfo(compiler::Node* pc);

  // Compute the start of the module bytes (pc for offset 0).
  compiler::Node* GetModuleBytesStart();

  // Compute the pc offset from the given pc.
  compiler::Node* GetOffsetFromPc(compiler::Node* pc);

  // Compute the pc from a given offset (using the side table).
  compiler::Node* GetPcFromOffset(compiler::Node* offset);

  CodeStubAssembler::Variable& GetAccumulatorVariable(ValueType type);

  void DoFlushAccumulator(bool invalidate);

  int handler_index_;
  CodeStubAssembler::Variable accumulator_gp_;
  CodeStubAssembler::Variable accumulator_fp_;
  CodeStubAssembler::Variable pc_;
  CodeStubAssembler::Variable sp_;
  CodeStubAssembler::Variable dispatch_table_;
  CodeStubAssembler::Variable side_table_;

  bool disable_stack_check_across_call_ = false;
  compiler::Node* stack_pointer_before_call_ = nullptr;

  DISALLOW_COPY_AND_ASSIGN(LiftoffAssembler);
};

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_LIFTOFF_ASSEMBLER_H_
