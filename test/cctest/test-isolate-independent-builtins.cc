// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {
namespace test_isolate_independent_builtins {

#if defined(__APPLE__)
#define INCBIN_SECTION ".section .const_data\n"
#else
#define INCBIN_SECTION ".section .rodata\n"
#endif

__asm__(INCBIN_SECTION
        ".global test_string_bytes\n"
        ".balign 16\n"
        "test_string_bytes:\n"
        ".incbin \"test/cctest/test-isolate-independent-builtins0.bin\"\n");
extern "C" V8_ALIGNED(16) const char test_string_bytes[];

#undef INCBIN_SECTION

TEST(IncbinInRodata) {
  CHECK_EQ(0, std::strcmp("0123456789\n", test_string_bytes));
}

}  // namespace test_isolate_independent_builtins
}  // namespace internal
}  // namespace v8
