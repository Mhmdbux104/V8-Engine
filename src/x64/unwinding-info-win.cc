// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/x64/unwinding-info-win.h"

#if defined(V8_OS_WIN) && defined(V8_TARGET_ARCH_X64)

#include <versionhelpers.h>
#include "src/base/win32-headers.h"

namespace v8 {
namespace internal {
namespace Win64UnwindInfo {

struct CodeRangeUnwindingRecord {
  RUNTIME_FUNCTION runtime_function;
  V8UnwindData unwind_info;
  void* dynamic_table;
};

typedef DWORD(NTAPI* PFnRtlAddGrowableFunctionTable)(
    PVOID* DynamicTable, PRUNTIME_FUNCTION FunctionTable, DWORD EntryCount,
    DWORD MaximumEntryCount, ULONG_PTR RangeBase, ULONG_PTR RangeEnd);
static PFnRtlAddGrowableFunctionTable addGrowableFunctionTable = nullptr;

typedef void(NTAPI* PFnRtlDeleteGrowableFunctionTable)(PVOID DynamicTable);
static PFnRtlDeleteGrowableFunctionTable deleteGrowableFunctionTable = nullptr;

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
  addGrowableFunctionTable = (PFnRtlAddGrowableFunctionTable)GetProcAddress(
      ntdll_module, "RtlAddGrowableFunctionTable");
  deleteGrowableFunctionTable =
      (PFnRtlDeleteGrowableFunctionTable)GetProcAddress(
          ntdll_module, "RtlDeleteGrowableFunctionTable");
}

static bool AddGrowableFunctionTable(PVOID* DynamicTable,
                                     PRUNTIME_FUNCTION FunctionTable,
                                     DWORD EntryCount, DWORD MaximumEntryCount,
                                     ULONG_PTR RangeBase, ULONG_PTR RangeEnd) {
  LoadNtdllUnwindingFunctions();
  if (addGrowableFunctionTable != nullptr) {
    *DynamicTable = nullptr;
    DWORD status =
        addGrowableFunctionTable(DynamicTable, FunctionTable, EntryCount,
                                 MaximumEntryCount, RangeBase, RangeEnd);
    DCHECK((status == 0 && *DynamicTable != nullptr) ||
           status == 0xC000009A);  // STATUS_INSUFFICIENT_RESOURCES
    return (status == 0);
  }

  return !IsWindows8OrGreater();
}

static bool DeleteGrowableFunctionTable(PVOID dynamic_table) {
  LoadNtdllUnwindingFunctions();
  if (deleteGrowableFunctionTable != nullptr) {
    deleteGrowableFunctionTable(dynamic_table);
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

}  // namespace Win64UnwindInfo
}  // namespace internal
}  // namespace v8

#endif  // defined(V8_OS_WIN) && defined(V8_TARGET_ARCH_X64)
