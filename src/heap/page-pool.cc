// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/page-pool.h"

#include "src/execution/isolate.h"
#include "src/heap/memory-allocator.h"
#include "src/heap/mutable-page-metadata.h"
#include "src/tasks/cancelable-task.h"

namespace v8 {
namespace internal {

PagePool::~PagePool() {
  DCHECK(shared_pool_.empty());
  DCHECK(local_pools.empty());
}

class ReleasePooledChunksTask : public CancelableTask {
 public:
  explicit ReleasePooledChunksTask(Isolate* isolate, PagePool* pool, size_t id)
      : CancelableTask(isolate), isolate_(isolate), pool_(pool), id_(id) {}

  ~ReleasePooledChunksTask() override = default;
  ReleasePooledChunksTask(const ReleasePooledChunksTask&) = delete;
  ReleasePooledChunksTask& operator=(const ReleasePooledChunksTask&) = delete;

 private:
  void RunInternal() override {
    size_t count = pool_->ReleaseUpTo(id_);
    if (v8_flags.trace_gc_nvp) {
      isolate_->PrintWithTimestamp("Removed %zu pages from the shared pool.\n",
                                   count);
    }
  }

  Isolate* const isolate_;
  PagePool* const pool_;
  const size_t id_;
};

void PagePool::ReleaseDelayed(Isolate* isolate) {
  base::MutexGuard guard(&mutex_);
  auto it = local_pools.find(isolate);

  size_t id = next_id_++;

  if (it != local_pools.end()) {
    DCHECK(!it->second.empty());
    for (MutablePageMetadata* page : it->second) {
      shared_pool_.push_back(std::make_pair(page, id));
    }
    local_pools.erase(it);
  }

  // Always post task when there are pages in the shared pool.
  if (!shared_pool_.empty()) {
    static constexpr double kReleaseTaskDelayInSeconds = 3.0;
    isolate->task_runner()->PostDelayedTask(
        std::make_unique<ReleasePooledChunksTask>(isolate, this, id),
        kReleaseTaskDelayInSeconds);
  }
}

void PagePool::ReleaseOnTearDown(Isolate* isolate) {
  base::MutexGuard guard(&mutex_);
  auto it = local_pools.find(isolate);

  size_t id = next_id_++;

  if (it != local_pools.end()) {
    DCHECK(!it->second.empty());
    for (MutablePageMetadata* page : it->second) {
      shared_pool_.push_back(std::make_pair(page, id));
    }
    local_pools.erase(it);
  }

  // Always post task when there are pages in the shared pool.
  if (!shared_pool_.empty()) {
    IsolateGroup* group = isolate->isolate_group();
    // Holding this mutex allows us to schedule a task for and on
    // `isolate_for_task_runner_` without it tearing down in the mean time.
    base::MutexGuard group_guard(group->mutex());
    Isolate* target_isolate = nullptr;

    for (Isolate* entry : group->isolates_) {
      if (entry != isolate) {
        target_isolate = entry;
        break;
      }
    }

    if (target_isolate) {
      static constexpr double kReleaseTaskDelayInSeconds = 3.0;
      target_isolate->task_runner()->PostDelayedTask(
          std::make_unique<ReleasePooledChunksTask>(target_isolate, this, id),
          kReleaseTaskDelayInSeconds);
    } else {
      for (auto entry : shared_pool_) {
        MemoryAllocator::DeleteMemoryChunk(entry.first);
      }
      shared_pool_.clear();
    }
  }
}

void PagePool::ReleaseImmediately(Isolate* isolate) {
  std::vector<MutablePageMetadata*> pages_to_free;

  {
    base::MutexGuard guard(&mutex_);
    auto it = local_pools.find(isolate);

    if (it != local_pools.end()) {
      DCHECK(!it->second.empty());
      pages_to_free = std::move(it->second);
      local_pools.erase(it);
    }
  }

  for (MutablePageMetadata* page : pages_to_free) {
    MemoryAllocator::DeleteMemoryChunk(page);
  }
}

void PagePool::TearDown() {
  DCHECK(local_pools.empty());

  for (auto entry : shared_pool_) {
    MemoryAllocator::DeleteMemoryChunk(entry.first);
  }
  shared_pool_.clear();
}

size_t PagePool::ReleaseUpTo(size_t id) {
  std::vector<MutablePageMetadata*> pages_to_free;

  {
    base::MutexGuard guard(&mutex_);
    std::erase_if(shared_pool_, [&pages_to_free, id](auto entry) {
      if (entry.second <= id) {
        pages_to_free.push_back(entry.first);
        return true;
      }

      return false;
    });
  }

  for (MutablePageMetadata* page : pages_to_free) {
    MemoryAllocator::DeleteMemoryChunk(page);
  }

  return pages_to_free.size();
}

size_t PagePool::GetCount(Isolate* isolate) const {
  base::MutexGuard guard(&mutex_);
  auto it = local_pools.find(isolate);
  if (it != local_pools.end()) {
    return it->second.size();
  }

  return 0;
}

size_t PagePool::GetSharedCount() const {
  base::MutexGuard guard(&mutex_);
  return shared_pool_.size();
}

size_t PagePool::GetTotalCount() const {
  base::MutexGuard guard(&mutex_);
  size_t count = shared_pool_.size();

  for (auto& entry : local_pools) {
    count += entry.second.size();
  }

  return count;
}

void PagePool::Add(Isolate* isolate, MutablePageMetadata* chunk) {
  // This method is called only on the main thread and only during the
  // atomic pause so a lock is not needed.
  DCHECK_NOT_NULL(chunk);
  DCHECK_EQ(chunk->size(), PageMetadata::kPageSize);
  DCHECK(!chunk->Chunk()->IsLargePage());
  DCHECK(!chunk->Chunk()->IsTrusted());
  DCHECK_NE(chunk->Chunk()->executable(), EXECUTABLE);
  chunk->ReleaseAllAllocatedMemory();
  base::MutexGuard guard(&mutex_);
  local_pools[isolate].push_back(chunk);
}

MutablePageMetadata* PagePool::Acquire(Isolate* isolate) {
  base::MutexGuard guard(&mutex_);
  // Pages in this pool will be flushed soon. Take them first.
  if (!shared_pool_.empty()) {
    MutablePageMetadata* page = shared_pool_.back().first;
    shared_pool_.pop_back();
    return page;
  }

  auto it = local_pools.find(isolate);
  if (it == local_pools.end()) it = local_pools.begin();
  if (it != local_pools.end()) {
    std::vector<MutablePageMetadata*>& pages = it->second;
    DCHECK(!pages.empty());

    MutablePageMetadata* result = pages.back();
    pages.pop_back();

    if (pages.empty()) {
      local_pools.erase(it);
    }

    return result;
  }

  return nullptr;
}

}  // namespace internal
}  // namespace v8
