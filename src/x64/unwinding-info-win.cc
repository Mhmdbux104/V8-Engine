// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/x64/unwinding-info-win.h"

#if defined(V8_OS_WIN) && defined(V8_TARGET_ARCH_X64)

#include <versionhelpers.h>
#include "src/x64/assembler-x64.h"

namespace v8 {
namespace internal {
namespace Win64UnwindInfo {

v8::UnhandledExceptionCallback unhandled_exception_callback_g = nullptr;

void SetUnhandledExceptionCallback(
    v8::UnhandledExceptionCallback unhandled_exception_callback) {
  unhandled_exception_callback_g = unhandled_exception_callback;
}

extern "C" int CrashForExceptionInNonABICompliantCodeRange(
    PEXCEPTION_RECORD ExceptionRecord, ULONG64 EstablisherFrame,
    PCONTEXT ContextRecord, PDISPATCHER_CONTEXT DispatcherContext) {
  if (unhandled_exception_callback_g != nullptr) {
    EXCEPTION_POINTERS info = {ExceptionRecord, ContextRecord};
    return unhandled_exception_callback_g(&info);
  }
  return 0;
}

V8UnwindData::V8UnwindData() {
  unwind_info.Version = 1;
  unwind_info.Flags = UNW_FLAG_EHANDLER;
  unwind_info.SizeOfProlog = kRbpPrefixLength;
  unwind_info.CountOfCodes = kRbpPrefixCodes;
  unwind_info.FrameRegister = 5;  // rbp
  unwind_info.FrameOffset = 0;

  unwind_codes[0].CodeOffset = kRbpPrefixLength;  // movq rbp, rsp
  unwind_codes[0].UnwindOp = UWOP_SET_FPREG;
  unwind_codes[0].OpInfo = 0;

  unwind_codes[1].CodeOffset = kPushRbpInstructionLength;  // push rbp
  unwind_codes[1].UnwindOp = UWOP_PUSH_NONVOL;
  unwind_codes[1].OpInfo = 5;  // rbp
}

struct CodeRangeUnwindingRecord {
  RUNTIME_FUNCTION runtime_function;
  V8UnwindData unwind_info;
  uint32_t exception_handler;
  uint8_t exception_thunk[12];
  void* dynamic_table;
};

static decltype(
    &::RtlAddGrowableFunctionTable) add_growable_function_table_func = nullptr;
static decltype(
    &::RtlDeleteGrowableFunctionTable) delete_growable_function_table_func =
    nullptr;

static void LoadNtdllUnwindingFunctions() {
  static bool loaded = false;
  if (loaded) {
    return;
  }
  loaded = true;

  // Load functions from the ntdll.dll module.
  HMODULE ntdll_module =
      LoadLibraryEx(L"ntdll.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  DCHECK(ntdll_module != nullptr);

  // This fails on Windows 7.
  add_growable_function_table_func =
      reinterpret_cast<decltype(&::RtlAddGrowableFunctionTable)>(
          ::GetProcAddress(ntdll_module, "RtlAddGrowableFunctionTable"));
  delete_growable_function_table_func =
      reinterpret_cast<decltype(&::RtlDeleteGrowableFunctionTable)>(
          ::GetProcAddress(ntdll_module, "RtlDeleteGrowableFunctionTable"));
}

static bool AddGrowableFunctionTable(PVOID* DynamicTable,
                                     PRUNTIME_FUNCTION FunctionTable,
                                     DWORD EntryCount, DWORD MaximumEntryCount,
                                     ULONG_PTR RangeBase, ULONG_PTR RangeEnd) {
  LoadNtdllUnwindingFunctions();
  if (add_growable_function_table_func != nullptr) {
    *DynamicTable = nullptr;
    DWORD status = add_growable_function_table_func(
        DynamicTable, FunctionTable, EntryCount, MaximumEntryCount, RangeBase,
        RangeEnd);
    DCHECK((status == 0 && *DynamicTable != nullptr) ||
           status == 0xC000009A);  // STATUS_INSUFFICIENT_RESOURCES
    return (status == 0);
  }

  return !IsWindows8OrGreater();
}

static bool DeleteGrowableFunctionTable(PVOID dynamic_table) {
  LoadNtdllUnwindingFunctions();
  if (delete_growable_function_table_func != nullptr) {
    delete_growable_function_table_func(dynamic_table);
    return true;
  }

  return !IsWindows8OrGreater();
}

void RegisterNonABICompliantCodeRange(void* start, size_t size_in_bytes) {
  CodeRangeUnwindingRecord* record = new (start) CodeRangeUnwindingRecord();

  // We assume that the first page of the code range is executable and
  // committed and reserved to contain PDATA/XDATA.

  // All addresses are 32bit relative offsets to start.
  record->runtime_function.BeginAddress = 0;
  record->runtime_function.EndAddress = static_cast<DWORD>(size_in_bytes);
  record->runtime_function.UnwindData =
      offsetof(CodeRangeUnwindingRecord, unwind_info);

  record->exception_handler =
      offsetof(CodeRangeUnwindingRecord, exception_thunk);

  // Hardcoded thunk.
  // mov imm64, rax
  record->exception_thunk[0] = 0x48;
  record->exception_thunk[1] = 0xb8;

  void* handler =
      reinterpret_cast<void*>(&CrashForExceptionInNonABICompliantCodeRange);
  memcpy(&record->exception_thunk[2], &handler, 8);

  // jmp rax
  record->exception_thunk[10] = 0xff;
  record->exception_thunk[11] = 0xe0;

  CHECK(AddGrowableFunctionTable(
      &record->dynamic_table, &record->runtime_function, 1, 1,
      reinterpret_cast<DWORD64>(start),
      reinterpret_cast<DWORD64>(reinterpret_cast<uint8_t*>(start) +
                                size_in_bytes)));

  // Protect reserved page against modifications.
  DWORD old_protect;
  CHECK(VirtualProtect(start, sizeof(CodeRangeUnwindingRecord),
                       PAGE_EXECUTE_READ, &old_protect));
}

void UnregisterNonABICompliantCodeRange(void* start) {
  CodeRangeUnwindingRecord* record =
      reinterpret_cast<CodeRangeUnwindingRecord*>(start);

  CHECK(DeleteGrowableFunctionTable(record->dynamic_table));
}

void XdataEncoder::onPushRbp() {
  current_push_rbp_offset_ = assembler_.pc_offset() - kPushRbpInstructionLength;
}

void XdataEncoder::onMovRbpRsp() {
  if (current_push_rbp_offset_ >= 0 &&
      current_push_rbp_offset_ == assembler_.pc_offset() - kRbpPrefixLength) {
    fp_offsets_.push_back(current_push_rbp_offset_);
  }
}

}  // namespace Win64UnwindInfo
}  // namespace internal
}  // namespace v8

#endif  // defined(V8_OS_WIN) && defined(V8_TARGET_ARCH_X64)
