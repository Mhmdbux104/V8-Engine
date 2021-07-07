// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/trap-handler/trap-handler-simulator.h"

#include "include/v8.h"
#include "src/codegen/macro-assembler-inl.h"
#include "src/execution/simulator.h"
#include "src/trap-handler/trap-handler.h"
#include "test/common/assembler-tester.h"
#include "test/unittests/test-utils.h"

#if !V8_HOST_ARCH_X64 || !V8_TARGET_ARCH_ARM64
#error "Only include this file on arm64 simulator builds on x64."
#endif

namespace v8 {
namespace internal {

constexpr uintptr_t kFakePc = 11;

class SimulatorTrapHandlerTest : public TestWithIsolate {};

TEST_F(SimulatorTrapHandlerTest, ProbeMemorySuccess) {
  int x = 47;
  EXPECT_EQ(
      0u, trap_handler::ProbeMemory(reinterpret_cast<uintptr_t>(&x), kFakePc));
}

TEST_F(SimulatorTrapHandlerTest, ProbeMemoryFail) {
  constexpr uintptr_t kNullAddress = 0;
  EXPECT_DEATH_IF_SUPPORTED(trap_handler::ProbeMemory(kNullAddress, kFakePc),
                            "");
}

TEST_F(SimulatorTrapHandlerTest, ProbeMemoryWithLandingPad) {
  EXPECT_EQ(0u, trap_handler::GetRecoveredTrapCount());

  // Test that the trap handler can recover a memory access violation in
  // wasm code (we fake the wasm code and the access violation).
  std::unique_ptr<TestingAssemblerBuffer> buffer = AllocateAssemblerBuffer();
  constexpr Register scratch = x0;
  constexpr Register scratch2 = x1;
  MacroAssembler masm(nullptr, AssemblerOptions{}, CodeObjectRequired::kNo,
                      buffer->CreateView());
  masm.Push(scratch, scratch2);
  // Set the "thread in wasm" flag.
  masm.Mov(scratch,
           i_isolate()->thread_local_top()->thread_in_wasm_flag_address_);
  masm.Mov(scratch2, 1);
  masm.Str(scratch2, MemOperand(scratch, 0));
  // Generate an illegal memory access.
  masm.Mov(scratch, 0);
  uint32_t crash_offset = masm.pc_offset();
  masm.Str(scratch, MemOperand(scratch, 0));  // nullptr access
  uint32_t recovery_offset = masm.pc_offset();
  // Reset the "thread in wasm" flag.
  masm.Mov(scratch,
           i_isolate()->thread_local_top()->thread_in_wasm_flag_address_);
  masm.Mov(scratch2, 0);
  masm.Str(scratch2, MemOperand(scratch, 0));
  // And return.
  masm.Pop(scratch, scratch2);
  masm.Ret();

  CodeDesc desc;
  masm.GetCode(nullptr, &desc);

  constexpr bool kUseDefaultHandler = true;
  CHECK(v8::V8::EnableWebAssemblyTrapHandler(kUseDefaultHandler));

  trap_handler::ProtectedInstructionData protected_instruction{crash_offset,
                                                               recovery_offset};
  trap_handler::RegisterHandlerData(reinterpret_cast<Address>(desc.buffer),
                                    desc.instr_size, 1, &protected_instruction);

  // Now execute the code.
  buffer->MakeExecutable();
  GeneratedCode<void> code = GeneratedCode<void>::FromAddress(
      i_isolate(), reinterpret_cast<Address>(desc.buffer));

  // TODO(clemensb): This should pass after adding memory probing in the
  // simulator.
  // code.Call();
  // EXPECT_EQ(1u, trap_handler::GetRecoveredTrapCount());

  EXPECT_DEATH_IF_SUPPORTED(code.Call(), "");
}

}  // namespace internal
}  // namespace v8
