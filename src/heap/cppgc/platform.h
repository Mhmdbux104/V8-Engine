// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_PLATFORM_H_
#define V8_HEAP_CPPGC_PLATFORM_H_

#include <string>

#include "include/cppgc/internal/api-constants.h"
#include "include/cppgc/platform.h"
#include "include/cppgc/source-location.h"
#include "src/base/macros.h"

namespace cppgc::internal {

class HeapBase;

#if defined(__clang__)
// Attribute const allows the compiler to assume that
// SingleNormalSpaceFlag::g_flag_ doesn't change (e.g. across calls) and thereby
// avoid redundant loads.
#define CPPGC_CONST __attribute__((const))
#define CPPGC_REQUIRE_CONSTANT_INIT \
  __attribute__((require_constant_initialization))
#else  // defined(__clang__)
#define CPPGC_CONST
#define CPPGC_REQUIRE_CONSTANT_INIT
#endif  // defined(__clang__)

class SingleNormalSpaceFlag final {
 public:
  V8_INLINE CPPGC_CONST static uintptr_t Get() { return g_flag_.flag; }
  V8_INLINE static void Set(bool value) { g_flag_.flag = value; }

 private:
  static union alignas(api_constants::kCachelineSize) Flag {
    bool flag = false;
    char cache_line[api_constants::kCachelineSize];
  } g_flag_ CPPGC_REQUIRE_CONSTANT_INIT;

  SingleNormalSpaceFlag() = delete;
};

#undef CPPGC_REQUIRE_CONSTANT_INIT
#undef CPPGC_CONST

class V8_EXPORT_PRIVATE FatalOutOfMemoryHandler final {
 public:
  using Callback = void(const std::string&, const SourceLocation&, HeapBase*);

  FatalOutOfMemoryHandler() = default;
  explicit FatalOutOfMemoryHandler(HeapBase* heap) : heap_(heap) {}

  [[noreturn]] void operator()(
      const std::string& reason = std::string(),
      const SourceLocation& = SourceLocation::Current()) const;

  void SetCustomHandler(Callback*);

  // Disallow copy/move.
  FatalOutOfMemoryHandler(const FatalOutOfMemoryHandler&) = delete;
  FatalOutOfMemoryHandler& operator=(const FatalOutOfMemoryHandler&) = delete;

 private:
  HeapBase* heap_ = nullptr;
  Callback* custom_handler_ = nullptr;
};

// Gets the global OOM handler that is not bound to any specific Heap instance.
FatalOutOfMemoryHandler& GetGlobalOOMHandler();

// Gets the gobal PageAllocator that is not bound to any specific Heap instance.
PageAllocator& GetGlobalPageAllocator();

}  // namespace cppgc::internal

#endif  // V8_HEAP_CPPGC_PLATFORM_H_
