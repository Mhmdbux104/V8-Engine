// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <signal.h>

#include "testing/gtest/include/gtest/gtest.h"

#include "src/allocation.h"
#include "src/assembler-inl.h"
#include "src/base/page-allocator.h"
#include "src/macro-assembler-inl.h"
#include "src/simulator.h"
#include "src/trap-handler/trap-handler.h"
#include "src/vector.h"

#include "test/common/assembler-tester.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {
constexpr bool use_default_handler = true;

bool g_test_handler_executed = false;
struct sigaction g_old_segv_action;
struct sigaction g_old_fpe_action;
struct sigaction g_old_bus_action;  // We get SIGBUS on Mac sometimes.
// The recovery address allows us to recover from an intentional crash.
Address g_recovery_address;
}  // namespace

#define __ masm.

class TrapHandlerTest : public TestWithIsolate {
 protected:
  void SetUp() override {
    v8::PageAllocator* page_allocator = i::GetPlatformPageAllocator();
    // We only need a single page.
    size_t size = page_allocator->AllocatePageSize();
    void* hint = page_allocator->GetRandomMmapAddr();
    i::VirtualMemory mem(page_allocator, size, hint, size);
    crash_address_ = mem.address();
    // Set the permissions of the memory to no-access.
    CHECK(
        mem.SetPermissions(crash_address_, size, v8::PageAllocator::kNoAccess));

    // Allocate a buffer for the generated code.
    size_t buffer_size;
    byte* buffer = AllocateAssemblerBuffer(
        &buffer_size, AssemblerBase::kMinimalBufferSize, GetRandomMmapAddr());
    buffer_ = Vector<byte>(buffer, buffer_size);

    MakeAssemblerBufferWritable(buffer_.start(), buffer_.size());

    InitRecoveryCode();

    // Set up a signal handler to recover from the expected crash.
    struct sigaction action;
    action.sa_sigaction = SignalHandler;
    sigemptyset(&action.sa_mask);
    action.sa_flags = SA_SIGINFO;
    sigaction(SIGSEGV, &action, &g_old_segv_action);
    sigaction(SIGFPE, &action, &g_old_fpe_action);
    sigaction(SIGBUS, &action, &g_old_bus_action);
  }

  void TearDown() override {
    CHECK(FreeAssemblerBuffer(buffer_.start(), buffer_.size()));
    CHECK(
        FreeAssemblerBuffer(recovery_buffer_.start(), recovery_buffer_.size()));
    trap_handler::RemoveTrapHandler();
    if (!g_test_handler_executed) {
      // Reset the signal handler, in case we are not the right one.
      sigaction(SIGSEGV, &g_old_segv_action, nullptr);
      sigaction(SIGFPE, &g_old_fpe_action, nullptr);
      sigaction(SIGBUS, &g_old_bus_action, nullptr);
    }
  }

  void InitRecoveryCode() {
    size_t buffer_size;
    byte* buffer = AllocateAssemblerBuffer(
        &buffer_size, AssemblerBase::kMinimalBufferSize, GetRandomMmapAddr());
    recovery_buffer_ = Vector<byte>(buffer, buffer_size);

    MacroAssembler masm(nullptr, AssemblerOptions{}, recovery_buffer_.start(),
                        recovery_buffer_.length(), CodeObjectRequired::kNo);
    int recovery_offset = __ pc_offset();
    __ Ret();
    CodeDesc desc;
    masm.GetCode(nullptr, &desc);
    MakeAssemblerBufferExecutable(recovery_buffer_.start(),
                                  recovery_buffer_.size());
    g_recovery_address =
        reinterpret_cast<Address>(desc.buffer + recovery_offset);
  }

  static void SignalHandler(int signal, siginfo_t* info, void* context) {
    // Reset the signal handler, in case we are not the right one.
    sigaction(SIGSEGV, &g_old_segv_action, nullptr);
    sigaction(SIGFPE, &g_old_fpe_action, nullptr);
    sigaction(SIGBUS, &g_old_bus_action, nullptr);

    g_test_handler_executed = true;
    // Set the $rip to the recovery code.
    ucontext_t* uc = reinterpret_cast<ucontext_t*>(context);
    uc->uc_mcontext.gregs[REG_RIP] = g_recovery_address;
  }

 public:
  void SetThreadInWasmFlag() {
    *reinterpret_cast<int*>(
        i_isolate()->thread_local_top()->thread_in_wasm_flag_address_) = 1;
  }

  bool GetThreadInWasmFlag() {
    return *reinterpret_cast<int*>(
        i_isolate()->thread_local_top()->thread_in_wasm_flag_address_);
  }

  void ResetThreadInWasmFlag() {
    *reinterpret_cast<int*>(
        i_isolate()->thread_local_top()->thread_in_wasm_flag_address_) = 0;
  }

  void ExecuteBuffer(Vector<byte> buffer) {
    MakeAssemblerBufferExecutable(buffer.start(), buffer.size());
    GeneratedCode<void>::FromAddress(i_isolate(),
                                     reinterpret_cast<Address>(buffer.start()))
        .Call();
  }
  void ExecuteAsWasm(Vector<byte> buffer) {
    // Check that we are not in WebAssembly yet.
    CHECK(!GetThreadInWasmFlag());
    SetThreadInWasmFlag();
    ExecuteBuffer(buffer);
    // We returned from the wasm function, we should still be in wasm.
    DCHECK_IMPLIES(!g_test_handler_executed, GetThreadInWasmFlag());
    ResetThreadInWasmFlag();
  }

  void ExecuteAsWasmExpectRecovery(Vector<byte> buffer) {
    CHECK(!g_test_handler_executed);
    ExecuteAsWasm(buffer);
    CHECK(g_test_handler_executed);
    g_test_handler_executed = false;
    CHECK(!GetThreadInWasmFlag());
  }

  void ExecuteExpectRecovery(Vector<byte> buffer) {
    CHECK(!g_test_handler_executed);
    ExecuteBuffer(buffer);
    CHECK(g_test_handler_executed);
    g_test_handler_executed = false;
  }

  static bool test_handler_executed() { return g_test_handler_executed; }

  // The start address of the virtual memory we use to cause an exception.
  Address crash_address_;

  Vector<byte> buffer_;

  Vector<byte> recovery_buffer_;
  size_t recovery_buffer_size_;
};

TEST_F(TrapHandlerTest, TestTrapHandlerRecovery) {
  Register scratch = rbx;
  MacroAssembler masm(nullptr, AssemblerOptions{}, buffer_.start(),
                      buffer_.length(), CodeObjectRequired::kNo);
  __ Move(scratch, crash_address_, RelocInfo::NONE);
  int crash_offset = __ pc_offset();
  __ testl(MemOperand(scratch, 0), Immediate(1));
  int recovery_offset = __ pc_offset();
  __ Ret();
  CodeDesc desc;
  masm.GetCode(nullptr, &desc);
  trap_handler::ProtectedInstructionData protected_instruction{crash_offset,
                                                               recovery_offset};
  trap_handler::RegisterHandlerData(reinterpret_cast<Address>(desc.buffer),
                                    desc.instr_size, 1, &protected_instruction);

  CHECK(v8::V8::EnableWebAssemblyTrapHandler(use_default_handler));

  ExecuteAsWasm(buffer_);
}

TEST_F(TrapHandlerTest, TestReleaseHandlerData) {
  Register scratch = rbx;
  MacroAssembler masm(nullptr, AssemblerOptions{}, buffer_.start(),
                      buffer_.length(), CodeObjectRequired::kNo);
  __ Move(scratch, crash_address_, RelocInfo::NONE);
  int crash_offset = __ pc_offset();
  __ testl(MemOperand(scratch, 0), Immediate(1));
  int recovery_offset = __ pc_offset();
  __ Ret();
  CodeDesc desc;
  masm.GetCode(nullptr, &desc);

  trap_handler::ProtectedInstructionData protected_instruction{crash_offset,
                                                               recovery_offset};
  int handler_id = trap_handler::RegisterHandlerData(
      reinterpret_cast<Address>(desc.buffer), desc.instr_size, 1,
      &protected_instruction);

  CHECK(v8::V8::EnableWebAssemblyTrapHandler(use_default_handler));

  ExecuteAsWasm(buffer_);

  // Deregister from the trap handler. The trap handler should not do the
  // recovery now.
  trap_handler::ReleaseHandlerData(handler_id);

  ExecuteAsWasmExpectRecovery(buffer_);
}

TEST_F(TrapHandlerTest, TestNoThreadInWasmFlag) {
  Register scratch = rbx;
  MacroAssembler masm(nullptr, AssemblerOptions{}, buffer_.start(),
                      buffer_.length(), CodeObjectRequired::kNo);
  __ Move(scratch, crash_address_, RelocInfo::NONE);
  int crash_offset = __ pc_offset();
  __ testl(MemOperand(scratch, 0), Immediate(1));
  int recovery_offset = __ pc_offset();
  __ Ret();
  CodeDesc desc;
  masm.GetCode(nullptr, &desc);

  trap_handler::ProtectedInstructionData protected_instruction{crash_offset,
                                                               recovery_offset};
  trap_handler::RegisterHandlerData(reinterpret_cast<Address>(desc.buffer),
                                    desc.instr_size, 1, &protected_instruction);

  CHECK(v8::V8::EnableWebAssemblyTrapHandler(use_default_handler));

  ExecuteExpectRecovery(buffer_);
}

TEST_F(TrapHandlerTest, TestCrashInWasmNoProtectedInstruction) {
  Register scratch = rbx;
  MacroAssembler masm(nullptr, AssemblerOptions{}, buffer_.start(),
                      buffer_.length(), CodeObjectRequired::kNo);
  int no_crash_offset = __ pc_offset();
  __ Move(scratch, crash_address_, RelocInfo::NONE);
  __ testl(MemOperand(scratch, 0), Immediate(1));
  // Offset where the crash is not happening.
  int recovery_offset = __ pc_offset();
  __ Ret();
  CodeDesc desc;
  masm.GetCode(nullptr, &desc);

  trap_handler::ProtectedInstructionData protected_instruction{no_crash_offset,
                                                               recovery_offset};
  trap_handler::RegisterHandlerData(reinterpret_cast<Address>(desc.buffer),
                                    desc.instr_size, 1, &protected_instruction);

  CHECK(v8::V8::EnableWebAssemblyTrapHandler(use_default_handler));

  ExecuteAsWasmExpectRecovery(buffer_);
}

TEST_F(TrapHandlerTest, TestCrashInWasmWrongCrashType) {
  Register scratch = rbx;
  MacroAssembler masm(nullptr, AssemblerOptions{}, buffer_.start(),
                      buffer_.length(), CodeObjectRequired::kNo);
  __ xorq(scratch, scratch);
  int crash_offset = __ pc_offset();
  __ divq(scratch);
  // Offset where the crash is not happening.
  int recovery_offset = __ pc_offset();
  __ Ret();
  CodeDesc desc;
  masm.GetCode(nullptr, &desc);

  trap_handler::ProtectedInstructionData protected_instruction{crash_offset,
                                                               recovery_offset};
  trap_handler::RegisterHandlerData(reinterpret_cast<Address>(desc.buffer),
                                    desc.instr_size, 1, &protected_instruction);

  CHECK(v8::V8::EnableWebAssemblyTrapHandler(use_default_handler));

  ExecuteAsWasmExpectRecovery(buffer_);
}

class CodeRunner : public v8::base::Thread {
 public:
  CodeRunner(TrapHandlerTest* test, Vector<byte> buffer)
      : Thread(Options("CodeRunner")), test_(test), buffer_(buffer) {}

  void Run() override { test_->ExecuteExpectRecovery(buffer_); }

 private:
  TrapHandlerTest* test_;
  Vector<byte> buffer_;
};

TEST_F(TrapHandlerTest, TestCrashInOtherThread) {
  Register scratch = rbx;
  MacroAssembler masm(nullptr, AssemblerOptions{}, buffer_.start(),
                      buffer_.length(), CodeObjectRequired::kNo);
  __ Move(scratch, crash_address_, RelocInfo::NONE);
  int crash_offset = __ pc_offset();
  __ testl(MemOperand(scratch, 0), Immediate(1));
  int recovery_offset = __ pc_offset();
  __ Ret();
  CodeDesc desc;
  masm.GetCode(nullptr, &desc);

  trap_handler::ProtectedInstructionData protected_instruction{crash_offset,
                                                               recovery_offset};
  trap_handler::RegisterHandlerData(reinterpret_cast<Address>(desc.buffer),
                                    desc.instr_size, 1, &protected_instruction);

  CHECK(v8::V8::EnableWebAssemblyTrapHandler(use_default_handler));

  CodeRunner runner(this, buffer_);
  CHECK(!GetThreadInWasmFlag());
  SetThreadInWasmFlag();
  runner.Start();
  runner.Join();
  CHECK(GetThreadInWasmFlag());
  ResetThreadInWasmFlag();
}

#undef __
}  // namespace wasm
}  // namespace internal
}  // namespace v8
