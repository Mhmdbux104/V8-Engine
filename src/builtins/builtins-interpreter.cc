// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils.h"
#include "src/builtins/builtins.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {

Handle<Code> Builtins::InterpreterPushArgsAndCall(
    BytecodeReceiverMode bytecode_receiver_mode,
    ConvertReceiverMode convert_receiver_hint, TailCallMode tail_call_mode,
    InterpreterPushArgsMode mode) {
  switch (mode) {
    case InterpreterPushArgsMode::kJSFunction:
      if (tail_call_mode == TailCallMode::kDisallow) {
        switch (bytecode_receiver_mode) {
          case BytecodeReceiverMode::kImplicitUndefined:
            return InterpreterPushUndefinedPushArgsAndCallFunction();
          case BytecodeReceiverMode::kExplicit:
            return InterpreterPushArgsAndCallFunction();
        }
      } else {
        CHECK_EQ(bytecode_receiver_mode, BytecodeReceiverMode::kExplicit);
        return InterpreterPushArgsAndTailCallFunction();
      }
    case InterpreterPushArgsMode::kWithFinalSpread:
      CHECK(tail_call_mode == TailCallMode::kDisallow);
      return InterpreterPushArgsAndCallWithFinalSpread();
    case InterpreterPushArgsMode::kOther:
      if (tail_call_mode == TailCallMode::kDisallow) {
        switch (bytecode_receiver_mode) {
          case BytecodeReceiverMode::kImplicitUndefined:
            return InterpreterPushUndefinedPushArgsAndCall();
          case BytecodeReceiverMode::kExplicit:
            return InterpreterPushArgsAndCall();
        }
      } else {
        CHECK_EQ(bytecode_receiver_mode, BytecodeReceiverMode::kExplicit);
        return InterpreterPushArgsAndTailCall();
      }
  }
  UNREACHABLE();
  return Handle<Code>::null();
}

void Builtins::Generate_InterpreterPushArgsAndCall(MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndCallImpl(
      masm, BytecodeReceiverMode::kExplicit, ConvertReceiverMode::kAny,
      TailCallMode::kDisallow, InterpreterPushArgsMode::kOther);
}

void Builtins::Generate_InterpreterPushArgsAndCallFunction(
    MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndCallImpl(
      masm, BytecodeReceiverMode::kExplicit, ConvertReceiverMode::kAny,
      TailCallMode::kDisallow, InterpreterPushArgsMode::kJSFunction);
}

void Builtins::Generate_InterpreterPushUndefinedPushArgsAndCall(
    MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndCallImpl(
      masm, BytecodeReceiverMode::kImplicitUndefined,
      ConvertReceiverMode::kNullOrUndefined, TailCallMode::kDisallow,
      InterpreterPushArgsMode::kOther);
}

void Builtins::Generate_InterpreterPushUndefinedPushArgsAndCallFunction(
    MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndCallImpl(
      masm, BytecodeReceiverMode::kImplicitUndefined,
      ConvertReceiverMode::kNullOrUndefined, TailCallMode::kDisallow,
      InterpreterPushArgsMode::kJSFunction);
}

void Builtins::Generate_InterpreterPushArgsAndCallWithFinalSpread(
    MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndCallImpl(
      masm, BytecodeReceiverMode::kExplicit, ConvertReceiverMode::kAny,
      TailCallMode::kDisallow, InterpreterPushArgsMode::kWithFinalSpread);
}

void Builtins::Generate_InterpreterPushArgsAndTailCall(MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndCallImpl(
      masm, BytecodeReceiverMode::kExplicit, ConvertReceiverMode::kAny,
      TailCallMode::kAllow, InterpreterPushArgsMode::kOther);
}

void Builtins::Generate_InterpreterPushArgsAndTailCallFunction(
    MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndCallImpl(
      masm, BytecodeReceiverMode::kExplicit, ConvertReceiverMode::kAny,
      TailCallMode::kAllow, InterpreterPushArgsMode::kJSFunction);
}

Handle<Code> Builtins::InterpreterPushArgsAndConstruct(
    InterpreterPushArgsMode mode) {
  switch (mode) {
    case InterpreterPushArgsMode::kJSFunction:
      return InterpreterPushArgsAndConstructFunction();
    case InterpreterPushArgsMode::kWithFinalSpread:
      return InterpreterPushArgsAndConstructWithFinalSpread();
    case InterpreterPushArgsMode::kOther:
      return InterpreterPushArgsAndConstruct();
  }
  UNREACHABLE();
  return Handle<Code>::null();
}

void Builtins::Generate_InterpreterPushArgsAndConstruct(MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndConstructImpl(
      masm, InterpreterPushArgsMode::kOther);
}

void Builtins::Generate_InterpreterPushArgsAndConstructWithFinalSpread(
    MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndConstructImpl(
      masm, InterpreterPushArgsMode::kWithFinalSpread);
}

void Builtins::Generate_InterpreterPushArgsAndConstructFunction(
    MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndConstructImpl(
      masm, InterpreterPushArgsMode::kJSFunction);
}

Handle<Code> Builtins::InterpreterPushArgsAndConstructArray(
    BytecodeReceiverMode bytecode_receiver_mode) {
  switch (bytecode_receiver_mode) {
    case BytecodeReceiverMode::kImplicitUndefined:
      return InterpreterPushUndefinedPushArgsAndConstructArray();
    case BytecodeReceiverMode::kExplicit:
      return InterpreterPushArgsAndConstructArray();
  }
  UNREACHABLE();
  return Handle<Code>::null();
}

void Builtins::Generate_InterpreterPushArgsAndConstructArray(
    MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndConstructArrayImpl(
      masm, BytecodeReceiverMode::kExplicit);
}

void Builtins::Generate_InterpreterPushUndefinedPushArgsAndConstructArray(
    MacroAssembler* masm) {
  return Generate_InterpreterPushArgsAndConstructArrayImpl(
      masm, BytecodeReceiverMode::kImplicitUndefined);
}

}  // namespace internal
}  // namespace v8
