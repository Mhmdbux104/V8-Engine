// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_MEMBER_H_
#define V8_HEAP_CPPGC_MEMBER_H_

#include "include/cppgc/member.h"

#if defined(CPPGC_CAGED_HEAP)
#include "src/heap/cppgc/caged-heap.h"
#endif  // defined(CPPGC_CAGED_HEAP)

namespace cppgc {
namespace internal {

#if defined(CPPGC_POINTER_COMPRESSION)
class CageBaseGlobal final {
 public:
  static void Update(uintptr_t base) {
    DCHECK_EQ(0u, base & (kCagedHeapReservationAlignment - 1));
    MemberBase::g_base = base;
  }

  static uintptr_t Get() { return MemberBase::g_base; }

 private:
  CageBaseGlobal() = delete;
};
#endif  // defined(CPPGC_POINTER_COMPRESSION)

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_MEMBER_H_
