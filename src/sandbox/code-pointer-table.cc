// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/code-pointer-table.h"

#include "src/builtins/builtins-inl.h"
#include "src/execution/isolate.h"
#include "src/logging/counters.h"
#include "src/sandbox/code-pointer-table-inl.h"

#ifdef V8_COMPRESS_POINTERS

namespace v8 {
namespace internal {

uint32_t CodePointerTable::Sweep(Space* space, Counters* counters) {
  uint32_t num_live_entries = GenericSweep(space);
  counters->code_pointers_count()->AddSample(num_live_entries);
  return num_live_entries;
}

void CodePointerTable::Initialize() {
  ExternalEntityTable<CodePointerTableEntry,
                      kCodePointerTableReservationSize>::Initialize();
  CHECK(ThreadIsolation::WriteProtectMemory(
      base(), kCodePointerTableReservationSize,
      PageAllocator::Permission::kNoAccess));
}

DEFINE_LAZY_LEAKY_OBJECT_GETTER(CodePointerTable,
                                GetProcessWideCodePointerTable)

DEFINE_LAZY_LEAKY_OBJECT_GETTER(WasmCodePointerTable,
                                GetProcessWideWasmCodePointerTable)

#include <sys/mman.h>

void WasmCodePointerTable::Initialize() {
  base_ = mmap((void*)0x4140000, kWasmCodePointerTableReservationSize,
               PROT_READ | PROT_WRITE,
               MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE | MAP_FIXED, -1, 0);
  CHECK_NE(base_, MAP_FAILED);

  // DCHECK_EQ(
  //     Wrap(Builtins::CppEntryOf(Builtin::kWasmToOnHeapWasmToJsTrampoline)),
  //     kWasmToOnHeapWasmToJsTrampoline);
  // DCHECK_EQ(Wrap(Builtins::CppEntryOf(Builtin::kWasmToJsWrapperInvalidSig)),
  //           kWasmToJsWrapperInvalidSig);
  // DCHECK_EQ(Wrap(Builtins::CppEntryOf(Builtin::kWasmToJsWrapperAsm)),
  //           kWasmToJsWrapperAsm);
}

namespace {
struct WasmCodePointerTableCode {
  // uint64_t jmp;
  std::atomic<Address> address;
};
static_assert(sizeof(WasmCodePointerTableCode) ==
                  WasmCodePointerTable::kEntrySize,
              "WasmCodePointerTableCode must be equal to kEntrySize");
}  // namespace

// WasmCodePointerTable::Handle WasmCodePointerTable::CreateEntry(Address
// address) {
//   Handle handle = next_handle_.fetch_add(1);
//   WasmCodePointerTableCode* jit =
//       &static_cast<WasmCodePointerTableCode*>(base_)[handle];
//   jit->jmp = 0xff2502000000llu;
//   jit->address.store(address);
//   return handle;
// }

WasmCodePointerTable::Handle WasmCodePointerTable::Reserve(uint32_t count) {
  Handle start = next_handle_.fetch_add(count);
  Handle end = start + count;
  CHECK_LE(start, end);
  CHECK_LT(end, kEntryCount);

  for (Handle handle = start; handle < end; handle++) {
    WasmCodePointerTableCode* jit =
        &(static_cast<WasmCodePointerTableCode*>(base_)[handle]);
    // jit->jmp = 0x0000000225ffllu;
    jit->address.store(0, std::memory_order_relaxed);
  }
  return start;
}

void WasmCodePointerTable::UpdateEntry(Handle handle, Address address) {
  WasmCodePointerTableCode* jit =
      &(static_cast<WasmCodePointerTableCode*>(base_)[handle]);
  jit->address.store(address);
}

Address WasmCodePointerTable::At(Handle handle) {
  return reinterpret_cast<Address>(
      &(static_cast<WasmCodePointerTableCode*>(base_)[handle]));
}

WasmCodePointerTable::Handle WasmCodePointerTable::Wrap(Address address) {
  Handle handle = Reserve(1);
  UpdateEntry(handle, address);
  return handle;
}

// static
WasmCodePointerTable::Handle WasmCodePointerTable::BuiltinHandle(
    Builtin builtin, Isolate* isolate) {
  switch (builtin) {
    case Builtin::kWasmToOnHeapWasmToJsTrampoline:
      return isolate->wasm_builtin_handle() + kWasmToOnHeapWasmToJsTrampoline;
    case Builtin::kWasmToJsWrapperInvalidSig:
      return isolate->wasm_builtin_handle() + kWasmToJsWrapperInvalidSig;
    case Builtin::kWasmToJsWrapperAsm:
      return isolate->wasm_builtin_handle() + kWasmToJsWrapperAsm;
    default:
      UNREACHABLE();
  }

  // switch (builtin) {
  //   case Builtin::kWasmToOnHeapWasmToJsTrampoline:
  //   case Builtin::kWasmToJsWrapperInvalidSig:
  //   case Builtin::kWasmToJsWrapperAsm:
  //     return GetProcessWideWasmCodePointerTable()->Wrap(
  //         Builtins::EntryOf(builtin, isolate));
  //   default:
  //     UNREACHABLE();
  // }
}

bool WasmCodePointerTable::Contains(Address address) {
  Address base = reinterpret_cast<Address>(base_);
  return address >= base &&
         address < base + kWasmCodePointerTableReservationSize;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_COMPRESS_POINTERS
