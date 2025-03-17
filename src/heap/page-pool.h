// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_PAGE_POOL_H_
#define V8_HEAP_PAGE_POOL_H_

#include "absl/container/flat_hash_map.h"
#include "include/v8-platform.h"
#include "src/base/platform/mutex.h"

namespace v8 {
namespace internal {

class Isolate;
class MutablePageMetadata;

// Pool keeps pages allocated and accessible until explicitly flushed.
class PagePool {
 public:
  PagePool() = default;
  ~PagePool();

  PagePool(const PagePool&) = delete;
  PagePool& operator=(const PagePool&) = delete;

  // Adds page to the pool.
  void Add(Isolate* isolate, MutablePageMetadata* chunk);

  // Tries to get page from the pool. Order of priority for pools:
  //   (1) Shared pool.
  //   (2) Local pool for the isolate.
  //   (3) Steal from another isolate.
  MutablePageMetadata* Acquire(Isolate* isolate);

  // Releases pooled pages through a task a bit later. This gives other isolates
  // the chance to steal those pages.
  void ReleaseDelayed(
      Isolate* isolate,
      std::pair<Isolate*, std::shared_ptr<v8::TaskRunner>> task_runner);

  // Releases the pooled pages immediately.
  V8_EXPORT_PRIVATE void ReleaseImmediately(Isolate* isolate);

  // Releases all pooled pages. Only used on tear down.
  void ReleaseAllOnTearDown();

  // Released pool pages at least as old as `id`.
  size_t ReleaseUpTo(size_t id);

  // Returns the number of pages in the local pool for the given isolate.
  size_t GetCount(Isolate* isolate) const;

  // Returns the number of pages in the shared pool.
  size_t GetSharedCount() const;

  // Returns the number of pages cached in all local pools and the shared pool.
  size_t GetTotalCount() const;

 private:
  absl::flat_hash_map<Isolate*, std::vector<MutablePageMetadata*>> local_pools;
  std::vector<std::pair<MutablePageMetadata*, size_t>> shared_pool_;
  size_t next_id_ = 1;

  mutable base::Mutex mutex_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_PAGE_POOL_H_
