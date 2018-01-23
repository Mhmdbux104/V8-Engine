// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {
namespace test_isolate_independent_builtins {

#if defined(V8_CC_MSVC)
#error incbin not supported on MSVC
#endif

#if defined(V8_OS_MACOSX)
#define INCBIN_SECTION ".const_data\n"
#define INCBIN_MANGLE "_"
#define INCBIN_GLOBAL(NAME) ".globl " INCBIN_MANGLE NAME "\n"
#elif defined(V8_OS_WIN)
#define INCBIN_SECTION ".section .rodata\n"
#if defined(V8_TARGET_ARCH_X64)
#define INCBIN_MANGLE ""
#else
#define INCBIN_MANGLE "_"
#endif
#define INCBIN_GLOBAL(NAME) ".global " INCBIN_MANGLE NAME "\n"
#else
#define INCBIN_SECTION ".section .rodata\n"
#define INCBIN_MANGLE ""
#define INCBIN_GLOBAL(NAME) ".global " INCBIN_MANGLE NAME "\n"
#endif

// clang-format off
__asm__(INCBIN_SECTION
        INCBIN_GLOBAL("test_string_bytes")
        ".balign 16\n"
        INCBIN_MANGLE "test_string_bytes:\n"
        ".incbin \"test/cctest/test-isolate-independent-builtins0.bin\"\n");
extern "C" V8_ALIGNED(16) const char test_string_bytes[];
// clang-format on

#undef INCBIN_SECTION
#undef INCBIN_MANGLE
#undef INCBIN_GLOBAL

TEST(IncbinInRodata) {
  CHECK_EQ(0, std::strcmp("0123456789\n", test_string_bytes));
}

}  // namespace test_isolate_independent_builtins
}  // namespace internal
}  // namespace v8
