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
class V8_EXPORT_PRIVATE PagePool {
 public:
  PagePool() = default;
  ~PagePool();

  PagePool(const PagePool&) = delete;
  PagePool& operator=(const PagePool&) = delete;

  void Add(Isolate* isolate, MutablePageMetadata* chunk);
  MutablePageMetadata* Get(Isolate* isolate);

  void ReleaseDelayed(Isolate* isolate, v8::TaskRunner* task_runner);
  void ReleaseImmediately(Isolate* isolate);

  void ReleaseAll();
  void ReleaseUpTo(size_t id);

  size_t Count(Isolate* isolate) const;

 private:
  void ReleaseIsolate(Isolate* isolate, v8::TaskRunner* task_runner);

  absl::flat_hash_map<Isolate*, std::vector<MutablePageMetadata*>> local_pools;
  std::vector<std::pair<MutablePageMetadata*, size_t>> shared_pool_;
  size_t next_id_ = 1;

  mutable base::Mutex mutex_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_PAGE_POOL_H_
