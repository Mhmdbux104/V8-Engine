// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/platform.h"

#include "src/base/build_config.h"
#include "src/base/logging.h"
#include "src/heap/cppgc/gc-info-table.h"

#if defined(V8_LIBC_GLIBC)
extern "C" void* __libc_stack_end;  // NOLINT
#endif

namespace cppgc {
namespace internal {

static PageAllocator* g_page_allocator;

PageAllocator* GetPageAllocator() { return internal::g_page_allocator; }

void* GetStackStart() {
#if defined(V8_OS_POSIX) && !defined(V8_OS_MACOSX)
  pthread_attr_t attr;
  int error;
#if defined(V8_OS_FREEBSD)
  pthread_attr_init(&attr);
  error = pthread_attr_get_np(pthread_self(), &attr);
#else
  error = pthread_getattr_np(pthread_self(), &attr);
#endif  // defined(V8_OS_FREEBSD)
  if (!error) {
    void* base;
    size_t size;
    error = pthread_attr_getstack(&attr, &base, &size);
    CHECK(!error);
    pthread_attr_destroy(&attr);
    return reinterpret_cast<uint8_t*>(base) + size;
  }
  pthread_attr_destroy(&attr);
#if defined(V8_LIBC_GLIBC)
  // pthread_getattr_np can fail for the main thread. In this case
  // just like NaCl we rely on the __libc_stack_end to give us
  // the start of the stack.
  // See https://code.google.com/p/nativeclient/issues/detail?id=3431.
  return __libc_stack_end;
#else
  UNREACHABLE();
#endif

#elif defined(V8_OS_MACOSX)
  return pthread_get_stackaddr_np(pthread_self());

#elif defined(OS_WIN) && defined(COMPILER_MSVC)
// On Windows stack limits for the current thread are available in
// the thread information block (TIB). Its fields can be accessed through
// FS segment register on x86 and GS segment register on x86_64.
// On Windows ARM64, stack limits could be retrieved by calling
// GetCurrentThreadStackLimits. This API doesn't work on x86 and x86_64 here
// because it requires Windows 8+.
#if defined(V8_TARGET_ARCH_X64)
  return reinterpret_cast<void*>(__readgsqword(offsetof(NT_TIB64, StackBase)));
#elif defined(V8_TARGET_ARCH_IA32)
  return reinterpret_cast<void*>(__readfsdword(offsetof(NT_TIB, StackBase)));
#elif defined(V8_TARGET_ARCH_ARM64) || defined(V8_TARGET_ARCH_ARM)
  ULONG_PTR lowLimit, highLimit;
  ::GetCurrentThreadStackLimits(&lowLimit, &highLimit);
  return reinterpret_cast<void*>(highLimit);
#endif  // defined(V8_TARGET_ARCH_ARM64) || defined(V8_TARGET_ARCH_ARM)

#else
#error Unsupported GetStackStart on this platform.
#endif
}

}  // namespace internal

void InitializePlatform(PageAllocator* page_allocator) {
  internal::g_page_allocator = page_allocator;
  internal::GlobalGCInfoTable::Create(page_allocator);
}

void ShutdownPlatform() { internal::g_page_allocator = nullptr; }

}  // namespace cppgc
