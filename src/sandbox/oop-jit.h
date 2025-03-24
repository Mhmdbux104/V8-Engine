// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_OOP_JIT_H_
#define V8_SANDBOX_OOP_JIT_H_

#include <map>

#include "include/v8-oop-jit.h"
#include "src/base/address-region.h"
#include "src/base/macros.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/platform.h"
#include "src/base/small-vector.h"
#include "src/common/globals.h"
#include "src/flags/flags.h"

namespace v8 {
namespace internal {

static constexpr int kMaxJitOperations = 32;

using PlatformHandle = intptr_t;
static constexpr PlatformHandle kInvalidPlatformHandle = -1;
inline PlatformHandle ToPlatformHandle(void* handle) {
  return reinterpret_cast<PlatformHandle>(handle);
}

class JitPageAllocator final : public v8::PageAllocator {
 public:
  JitPageAllocator();
  ~JitPageAllocator() override = default;

  size_t AllocatePageSize() override { return allocate_page_size_; }

  size_t CommitPageSize() override { return commit_page_size_; }

  void SetRandomMmapSeed(int64_t seed) override {
    base::OS::SetRandomMmapSeed(seed);
  }

  void* GetRandomMmapAddr() override { return base::OS::GetRandomMmapAddr(); }

  void* AllocatePages(void* address, size_t size, size_t alignment,
                      v8::PageAllocator::Permission access) override;

  bool FreePages(void* address, size_t size) override;

  bool ReleasePages(void* address, size_t size, size_t new_size) override;

  bool SetPermissions(void* address, size_t size, Permission access) override;

  bool RecommitPages(void* address, size_t size, Permission access) override;

  bool DiscardSystemPages(void* address, size_t size) override;

  bool DecommitPages(void* address, size_t size) override;

  bool SealPages(void* address, size_t size) override;

  void SetBase(Address base) { base_ = base; }

 private:
  Address base_ = 0;
  size_t allocate_page_size_ = 0;
  size_t commit_page_size_ = 0;
  std::map<Address, PlatformHandle> memory_handles;
};

void SetConnectToJitServerFn(JitServerConnectFn fn);
void SetSendJitMessageFn(SendJitMessageFn fn);
void SetReceiveJitMessageFn(ReceiveJitMessageFn fn);

class JitOperation {
 public:
  enum class OperationType {
    // TODO(choongwoo.han): all writes need validation.
    kWriteUint64,
    kWriteUint32,
    kWriteUint8,
    kWriteTagged,
    kWriteBuf,
    kClearBytes,
    kAllocate,
    kFree,
  };

  JitOperation(OperationType type, Address addr, uint64_t value,
               uint64_t value2 = 0)
      : type_(type), addr_(addr), value_(value), value2_(value2) {}
  JitOperation() = default;
  ~JitOperation() = default;

  OperationType type() const { return type_; }
  Address addr() const { return addr_; }
  uint64_t value() const { return value_; }
  uint64_t value2() const { return value2_; }

 private:
  OperationType type_ = OperationType::kWriteUint64;
  Address addr_ = 0;
  uint64_t value_ = 0;
  uint64_t value2_ = 0;
};

class JitTransaction {
 public:
  ~JitTransaction() { Commit(); }
  V8_EXPORT_PRIVATE void Commit();

  void ClearBytes(Address addr, size_t len) {
    operations_.emplace_back(JitOperation::OperationType::kClearBytes, addr,
                             len);
    if (operations_.size() == kMaxJitOperations) Commit();
  }
  void WriteUint64(Address addr, uint64_t value) {
    operations_.emplace_back(JitOperation::OperationType::kWriteUint64, addr,
                             value);
    if (operations_.size() == kMaxJitOperations) Commit();
  }
  void WriteUint32(Address addr, uint32_t value) {
    operations_.emplace_back(JitOperation::OperationType::kWriteUint32, addr,
                             value);
    if (operations_.size() == kMaxJitOperations) Commit();
  }
  void WriteUint8(Address addr, uint8_t value) {
    operations_.emplace_back(JitOperation::OperationType::kWriteUint8, addr,
                             value);
    if (operations_.size() == kMaxJitOperations) Commit();
  }
  void WriteTagged(Address addr, Tagged_t value) {
    operations_.emplace_back(JitOperation::OperationType::kWriteTagged, addr,
                             value);
    if (operations_.size() == kMaxJitOperations) Commit();
  }
  void WriteBuf(Address addr, const uint8_t* buf, size_t size);
  template <typename T>
  void WriteValue(Address addr, T value) {
    if constexpr (sizeof(T) == 8) {
      WriteUint64(addr, *reinterpret_cast<uint64_t*>(&value));
    } else if constexpr (sizeof(T) == 4) {
      WriteUint32(addr, *reinterpret_cast<uint32_t*>(&value));
    } else if constexpr (sizeof(T) == 1) {
      WriteUint8(addr, *reinterpret_cast<uint8_t*>(&value));
    } else {
      WriteBuf(addr, reinterpret_cast<const uint8_t*>(&value), sizeof(T));
    }
  }
  template <>
  void WriteValue<uint64_t>(Address addr, uint64_t value) {
    WriteUint64(addr, value);
  }
  template <>
  void WriteValue<uint32_t>(Address addr, uint32_t value) {
    WriteUint32(addr, value);
  }
  template <>
  void WriteValue<uint8_t>(Address addr, uint8_t value) {
    WriteUint8(addr, value);
  }

 private:
  base::SmallVector<JitOperation, kMaxJitOperations> operations_;
};

class JitServer;
V8_EXPORT_PRIVATE JitServer* GetJitServer();

class V8_EXPORT_PRIVATE JitServer {
 public:
  JitServer() = default;
  JitServer(const JitServer&) = delete;
  JitServer& operator=(JitServer&) = delete;

  void Initialize();
  V8_INLINE static bool IsEnabled() {
    return v8_flags.oop_jit && GetJitServer()->GetPageAllocator() != nullptr;
  }

  base::Mutex* GetMutex() { return &mutex_; }

  JitPageAllocator* GetPageAllocator() { return page_allocator_; }

 private:
  JitPageAllocator* page_allocator_ = nullptr;
  base::Mutex mutex_;
};

class V8_EXPORT_PRIVATE JitServerBackend {
 public:
  JitServerBackend() = default;
  JitServerBackend(const JitServerBackend&) = delete;
  JitServerBackend& operator=(JitServerBackend&) = delete;

  void Initialize(v8::JitProcessHandle handle);
  bool ProcessMessage();
  void RunServer();

 private:
  void ProcessJitOperations(JitOperation* operations, size_t cnt);
  Address Allocate(void* hint, size_t size, size_t alignment);

  std::map<base::AddressRegion, std::pair<Address, PlatformHandle>,
           base::AddressRegion::EndAddressLess>
      regions_;
  v8::JitProcessHandle process_handle_ = nullptr;
  size_t allocate_page_size_ = 0;
};

V8_EXPORT_PRIVATE JitServerBackend* GetJitServerBackend();

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_OOP_JIT_H_
