// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/sandbox/oop-jit.h"

#ifdef V8_ENABLE_OOP_JIT
#include <windows.h>
#endif  // V8_ENABLE_OOP_JIT

#include "src/base/lazy-instance.h"

namespace v8 {
namespace internal {

DEFINE_LAZY_LEAKY_OBJECT_GETTER(JitServer, GetJitServer)

#ifdef V8_ENABLE_OOP_JIT

static JitServerConnectFn g_jit_server_connect_fn = nullptr;
static SendJitMessageFn g_send_jit_message_fn = nullptr;
static ReceiveJitMessageFn g_receive_jit_message_fn = nullptr;

void SetConnectToJitServerFn(JitServerConnectFn fn) {
  g_jit_server_connect_fn = fn;
}

void SetSendJitMessageFn(SendJitMessageFn fn) { g_send_jit_message_fn = fn; }

void SetReceiveJitMessageFn(ReceiveJitMessageFn fn) {
  g_receive_jit_message_fn = fn;
}

void SendJitMessage(const uint8_t* data, size_t size) {
  if (g_send_jit_message_fn) {
    g_send_jit_message_fn(data, size);
  }
}

void ReceiveJitMessage(uint8_t* data, size_t size) {
  if (g_receive_jit_message_fn) {
    g_receive_jit_message_fn(data, size);
  }
}

namespace {
typedef PVOID(__stdcall* MapViewOfFile3_t)(HANDLE, HANDLE, PVOID, ULONG64,
                                           SIZE_T, ULONG, ULONG,
                                           MEM_EXTENDED_PARAMETER*, ULONG);
MapViewOfFile3_t MapViewOfFile3 = nullptr;

typedef PVOID(__stdcall* UnmapViewOfFile2_t)(HANDLE, PVOID, ULONG);
UnmapViewOfFile2_t UnmapViewOfFile2 = nullptr;

typedef BOOL(__stdcall* VirtualUnlock_t)(HANDLE, PVOID, SIZE_T);
VirtualUnlock_t VirtualUnlock = nullptr;

void EnsureWin32Api() {
  if (!MapViewOfFile3) {
    MapViewOfFile3 = (MapViewOfFile3_t)GetProcAddress(
        GetModuleHandle(L"kernelbase.dll"), "MapViewOfFile3");
    CHECK(MapViewOfFile3);
    UnmapViewOfFile2 = (UnmapViewOfFile2_t)GetProcAddress(
        GetModuleHandle(L"kernelbase.dll"), "UnmapViewOfFile2");
    CHECK(UnmapViewOfFile2);
    VirtualUnlock = (VirtualUnlock_t)GetProcAddress(
        GetModuleHandle(L"kernelbase.dll"), "VirtualUnlockEx");
  }
}

HANDLE ToHandle(PlatformHandle handle) {
  return reinterpret_cast<HANDLE>(handle);
}

void* MapViewOfFileWithHint(HANDLE hMapFile, void* hint, size_t size) {
  const uint64_t offset = 0;
  void* base = MapViewOfFile3(hMapFile, GetCurrentProcess(), hint, offset, size,
                              0, PAGE_EXECUTE_READ, nullptr, 0);
  if (!base) {
    // If it fails, let the OS find an address.
    base = MapViewOfFile3(hMapFile, GetCurrentProcess(), NULL, offset, size, 0,
                          PAGE_EXECUTE_READ, nullptr, 0);
  }
  return base;
}

}  // namespace

JitPageAllocator::JitPageAllocator()
    : allocate_page_size_(base::OS::AllocatePageSize()),
      commit_page_size_(base::OS::CommitPageSize()) {
  EnsureWin32Api();
}

void* JitPageAllocator::AllocatePages(void* address, size_t size,
                                      size_t alignment,
                                      v8::PageAllocator::Permission access) {
  base::MutexGuard lock_guard(GetJitServer()->GetMutex());
  size_t cnt = 1;
  SendJitMessage(reinterpret_cast<uint8_t*>(&cnt), sizeof(cnt));
  JitOperation operation(JitOperation::OperationType::kAllocate, 0, size);
  SendJitMessage(reinterpret_cast<uint8_t*>(&operation), sizeof(operation));

  HANDLE hMapFile;
  ReceiveJitMessage(reinterpret_cast<uint8_t*>(&hMapFile), sizeof(hMapFile));
  if (!hMapFile) {
    uint32_t status = -1;
    ReceiveJitMessage(reinterpret_cast<uint8_t*>(&status), sizeof(status));
    CHECK_EQ(status, 1);
    return nullptr;
  }

  void* base = MapViewOfFileWithHint(hMapFile, address, size);
  // If base is nullptr, we're OOM.
  if (base != nullptr) {
    // If address is suitably aligned, we're done.
    uint8_t* aligned_base = reinterpret_cast<uint8_t*>(
        RoundUp(reinterpret_cast<uintptr_t>(base), alignment));
    if (base != aligned_base) {
      CHECK(UnmapViewOfFile2(GetCurrentProcess(), base, 0));

      // Add the maximum misalignment so we are guaranteed an aligned base
      // address in the allocated region.
      size_t padded_size = size + (alignment - allocate_page_size_);
      const int kMaxAttempts = 3;
      aligned_base = nullptr;
      for (int i = 0; i < kMaxAttempts; ++i) {
        // First, allocate enough size without hint.
        base = MapViewOfFileWithHint(hMapFile, nullptr, padded_size);
        if (base == nullptr) break;  // Can't allocate, we're OOM.

        // Try to trim the allocation by freeing the padded allocation and then
        // calling VirtualAlloc at the aligned base.
        CHECK(UnmapViewOfFile2(GetCurrentProcess(), base, 0));
        aligned_base = reinterpret_cast<uint8_t*>(
            RoundUp(reinterpret_cast<uintptr_t>(base), alignment));
        base = reinterpret_cast<uint8_t*>(
            MapViewOfFileWithHint(hMapFile, aligned_base, size));
        // We might not get the reduced allocation due to a race. In that case,
        // base will be nullptr.
        if (base != nullptr) break;
      }
    }
  }

  SendJitMessage(reinterpret_cast<uint8_t*>(&base), sizeof(base));
  if (base) {
    memory_handles[reinterpret_cast<Address>(base)] =
        ToPlatformHandle(hMapFile);
  } else {
    CloseHandle(hMapFile);
  }

  uint32_t status = -1;
  ReceiveJitMessage(reinterpret_cast<uint8_t*>(&status), sizeof(status));
  if (status != 0) {
    if (base) {
      memory_handles.erase(reinterpret_cast<Address>(base));
      UnmapViewOfFile2(GetCurrentProcess(), base, 0);
    }
    CloseHandle(hMapFile);
    return nullptr;
  }

  return base;
}

bool JitPageAllocator::FreePages(void* address, size_t size) {
  bool result = UnmapViewOfFile2(GetCurrentProcess(), address, 0);

  base::MutexGuard lock_guard(GetJitServer()->GetMutex());
  size_t cnt = 1;
  SendJitMessage(reinterpret_cast<uint8_t*>(&cnt), sizeof(cnt));
  JitOperation operation(JitOperation::OperationType::kFree,
                         reinterpret_cast<Address>(address), size);
  SendJitMessage(reinterpret_cast<uint8_t*>(&operation), sizeof(operation));

  uint32_t status = -1;
  ReceiveJitMessage(reinterpret_cast<uint8_t*>(&status), sizeof(status));
  CHECK_EQ(status, 0);

  CloseHandle(ToHandle(memory_handles[reinterpret_cast<Address>(address)]));
  memory_handles.erase(reinterpret_cast<Address>(address));

  return result;
}

bool JitPageAllocator::ReleasePages(void* address, size_t size,
                                    size_t new_size) {
  VirtualUnlock(GetCurrentProcess(),
                reinterpret_cast<uint8_t*>(address) + new_size,
                size - new_size);
  return true;
}

bool JitPageAllocator::SetPermissions(void* address, size_t size,
                                      Permission access) {
  if (access == Permission::kNoAccess) {
    VirtualUnlock(GetCurrentProcess(), address, size);
  }
  return true;
}

bool JitPageAllocator::RecommitPages(void* address, size_t size,
                                     Permission access) {
  return true;
}

bool JitPageAllocator::DiscardSystemPages(void* address, size_t size) {
  // TODO(choongwoo.han): Implement this.
  // return base::OS::DiscardSystemPages(address, size);
  return true;
}

bool JitPageAllocator::DecommitPages(void* address, size_t size) {
  VirtualUnlock(GetCurrentProcess(), address, size);
  return true;
}

bool JitPageAllocator::SealPages(void* address, size_t size) {
  // TODO(choongwoo.han): unreachable?
  return base::OS::SealPages(address, size);
}

DEFINE_LAZY_LEAKY_OBJECT_GETTER(JitServerBackend, GetJitServerBackend)

void JitTransaction::Commit() {
  if (operations_.empty()) {
    return;
  }

  base::MutexGuard lock_guard(GetJitServer()->GetMutex());

  size_t cnt = operations_.size();
  SendJitMessage(reinterpret_cast<uint8_t*>(&cnt), sizeof(cnt));
  SendJitMessage(reinterpret_cast<uint8_t*>(operations_.data()),
                 sizeof(JitOperation) * cnt);
  operations_.clear();

  uint32_t status = -1;
  ReceiveJitMessage(reinterpret_cast<uint8_t*>(&status), sizeof(status));
  CHECK_EQ(status, 0);
}

void JitTransaction::WriteBuf(Address addr, const uint8_t* buf, size_t size) {
  if (size == 0) return;

  base::MutexGuard lock_guard(GetJitServer()->GetMutex());

  operations_.emplace_back(JitOperation::OperationType::kWriteBuf, addr, size);

  size_t cnt = operations_.size();
  SendJitMessage(reinterpret_cast<uint8_t*>(&cnt), sizeof(cnt));
  SendJitMessage(reinterpret_cast<uint8_t*>(operations_.data()),
                 sizeof(JitOperation) * cnt);

  SendJitMessage(buf, size);
  operations_.clear();

  uint32_t status = -1;
  ReceiveJitMessage(reinterpret_cast<uint8_t*>(&status), sizeof(status));
  CHECK_EQ(status, 0);
}

void JitServer::Initialize() {
  if (!g_jit_server_connect_fn) {
    return;
  }
  CHECK(g_jit_server_connect_fn());
  page_allocator_ = new JitPageAllocator();
}

void JitServerBackend::Initialize(uintptr_t jit_pipe_handle) {
  HANDLE jit_pipe = ToHandle(jit_pipe_handle);
  HANDLE process_handle = NULL;
  CHECK(
      ReadFile(jit_pipe, &process_handle, sizeof(process_handle), NULL, NULL));
  process_handle_ = ToPlatformHandle(process_handle);
  jit_pipe_ = jit_pipe_handle;
}

void JitServerBackend::RunServer() {
  EnsureWin32Api();

  HANDLE jit_pipe = ToHandle(jit_pipe_);
  while (true) {
    size_t cnt;
    if (!ReadFile(jit_pipe, &cnt, static_cast<DWORD>(sizeof(cnt)), NULL,
                  NULL)) {
      exit(0);
    }

    std::vector<JitOperation> operations(cnt);
    CHECK(ReadFile(jit_pipe, operations.data(),
                   static_cast<DWORD>(sizeof(JitOperation) * cnt), NULL, NULL));

    uint32_t status = 0;
    for (auto& operation : operations) {
      Address target_addr = 0;
      if (operation.type() != JitOperation::OperationType::kAllocate &&
          operation.type() != JitOperation::OperationType::kFree) {
        base::AddressRegion key(operation.addr(), 0);
        auto it = regions_.upper_bound(key);
        CHECK(it != regions_.end());
        Address code_base = it->second.first;
        Address target_process_code_base = it->first.begin();
        target_addr = operation.addr() - target_process_code_base + code_base;
      }

      switch (operation.type()) {
        case JitOperation::OperationType::kWriteUint64: {
          base::Atomic64* addr = reinterpret_cast<base::Atomic64*>(target_addr);
          base::Relaxed_Store(addr,
                              static_cast<base::Atomic64>(operation.value()));
          break;
        }
        case JitOperation::OperationType::kWriteTagged:
        case JitOperation::OperationType::kWriteUint32: {
          base::Atomic32* addr = reinterpret_cast<base::Atomic32*>(target_addr);
          base::Relaxed_Store(addr,
                              static_cast<base::Atomic32>(operation.value()));
          break;
        }
        case JitOperation::OperationType::kWriteUint8: {
          base::Atomic8* addr = reinterpret_cast<base::Atomic8*>(target_addr);
          base::Relaxed_Store(addr,
                              static_cast<base::Atomic8>(operation.value()));
          break;
        }
        case JitOperation::OperationType::kWriteBuf: {
          CHECK(ReadFile(jit_pipe, reinterpret_cast<void*>(target_addr),
                         static_cast<DWORD>(operation.value()), NULL, NULL));
          break;
        }
        case JitOperation::OperationType::kClearBytes: {
          memset(reinterpret_cast<void*>(target_addr), 0, operation.value());
          break;
        }
        case JitOperation::OperationType::kAllocate: {
          size_t size = operation.value();
          DWORD size_high = size >> 32;
          // Create a file mapping object for shared memory
          HANDLE hMapFile = CreateFileMapping(
              INVALID_HANDLE_VALUE,  // Use paging file
              NULL,                  // Default security
              PAGE_EXECUTE_READWRITE,
              size_high,    // Maximum object size (high-order DWORD)
              (DWORD)size,  // Maximum object size (low-order DWORD)
              NULL);        // Name of mapping object
          if (!hMapFile) {
            CHECK(WriteFile(jit_pipe, &hMapFile, sizeof(hMapFile), NULL, NULL));
            status = 1;
            break;
          }

          HANDLE hMapFileCopy;
          HANDLE process_handle = ToHandle(process_handle_);
          DuplicateHandle(GetCurrentProcess(), hMapFile, process_handle,
                          &hMapFileCopy, 0, FALSE, DUPLICATE_SAME_ACCESS);
          CHECK(WriteFile(jit_pipe, &hMapFileCopy, sizeof(hMapFileCopy), NULL,
                          NULL));

          Address addr =
              (Address)MapViewOfFile(hMapFile, FILE_MAP_WRITE, 0, 0, 0);
          Address addr_on_target_process;
          CHECK(ReadFile(jit_pipe, &addr_on_target_process,
                         sizeof(addr_on_target_process), NULL, NULL));
          if (addr && addr_on_target_process) {
            base::AddressRegion region(addr_on_target_process, size);
            regions_[region] = std::make_pair(addr, ToPlatformHandle(hMapFile));
          } else {
            if (addr) UnmapViewOfFile(reinterpret_cast<void*>(addr));
            CloseHandle(hMapFile);
            status = 1;
          }
          break;
        }
        case JitOperation::OperationType::kFree: {
          Address addr = operation.addr();
          base::AddressRegion region(addr, operation.value());
          auto it = regions_.find(region);
          CHECK(it != regions_.end());
          UnmapViewOfFile(reinterpret_cast<void*>(it->second.first));
          CloseHandle(ToHandle(it->second.second));
          regions_.erase(it);
          break;
        }
      }
    }

    CHECK(WriteFile(jit_pipe, &status, sizeof(status), NULL, NULL));
  }
}
#endif  // V8_ENABLE_OOP_JIT

}  // namespace internal
}  // namespace v8
