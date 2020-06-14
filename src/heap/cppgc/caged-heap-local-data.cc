// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/internal/caged-heap-local-data.h"

#include <algorithm>
#include <type_traits>

#include "include/cppgc/platform.h"
#include "src/base/macros.h"

namespace cppgc {
namespace internal {

static_assert(
    std::is_trivially_default_constructible<FilterTable>::value,
    "To support lazy committing, FilterTable must be trivially constructible");

void FilterTable::Reset(PageAllocator* allocator) {
  // TODO(chromium:1029379): Change to manual implementation of
  // madvise(MADV_DONTNEED). MADV_DONTNEED better suits our needs than MADV_FREE
  // (used by the default allocator):
  // - MADV_FREE purges pages only on memory pressure, we can do it right away;
  // - we want here explicit zeroing, which is not guaranteed by MADV_FREE (e.g.
  // if a page was not purged).
  std::fill(table_.begin(), table_.end(), false);
  const uintptr_t begin = RoundUp(reinterpret_cast<uintptr_t>(table_.begin()),
                                  allocator->CommitPageSize());
  const uintptr_t end = RoundDown(reinterpret_cast<uintptr_t>(table_.end()),
                                  allocator->CommitPageSize());
  allocator->DiscardSystemPages(reinterpret_cast<void*>(begin), end - begin);
}

}  // namespace internal
}  // namespace cppgc
