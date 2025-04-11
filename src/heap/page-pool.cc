// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/page-pool.h"

#include "src/execution/isolate.h"
#include "src/heap/memory-allocator.h"
#include "src/heap/mutable-page-metadata.h"
#include "src/tasks/cancelable-task.h"

namespace v8::internal {

PagePool::~PagePool() {
  DCHECK(shared_pool_.empty());
  DCHECK(local_pools_.empty());
}
class PagePool::ReleasePooledChunksTask final : public CancelableTask {
 public:
  ReleasePooledChunksTask(Isolate* isolate, PagePool* pool,
                          InternalTime release_time)
      : CancelableTask(isolate),
        isolate_(isolate),
        pool_(pool),
        release_time_(release_time) {}

  ~ReleasePooledChunksTask() override = default;
  ReleasePooledChunksTask(const ReleasePooledChunksTask&) = delete;
  ReleasePooledChunksTask& operator=(const ReleasePooledChunksTask&) = delete;

 private:
  void RunInternal() override {
    const size_t count = pool_->ReleaseUpTo(release_time_);
    if (v8_flags.trace_gc_nvp) {
      isolate_->PrintWithTimestamp("Removed %zu pages from the shared pool.\n",
                                   count);
    }
  }

  Isolate* const isolate_;
  PagePool* const pool_;
  const InternalTime release_time_;
};

void PagePool::ReleaseOnTearDown(Isolate* isolate) {
  const InternalTime release_time =
      next_time_.fetch_add(1, std::memory_order_relaxed);

  bool shared_pool_populated = false;
  {
    base::MutexGuard guard(&mutex_);
    const auto it = local_pools_.find(isolate);
    if (it != local_pools_.end()) {
      DCHECK(!it->second.empty());
      shared_pool_.push_back(
          std::make_pair(release_time, std::move(it->second)));
      local_pools_.erase(it);
    }
    shared_pool_populated = !shared_pool_.empty();
  }

  // Always post task when there are pages in the shared pool.
  if (shared_pool_populated) {
    auto schedule_task = [this, isolate,
                          release_time](Isolate* target_isolate) {
      DCHECK_NE(isolate, target_isolate);
      USE(isolate);
      static constexpr base::TimeDelta kReleaseTaskDelayInSeconds =
          base::TimeDelta::FromSeconds(8);
      target_isolate->task_runner()->PostDelayedTask(
          std::make_unique<ReleasePooledChunksTask>(target_isolate, this,
                                                    release_time),
          kReleaseTaskDelayInSeconds.InSecondsF());
    };

    if (!isolate->isolate_group()->FindAnotherIsolateLocked(isolate,
                                                            schedule_task)) {
      // No other isolate could be found. Release pooled pages right away.
      {
        base::MutexGuard guard(&mutex_);
        shared_pool_.clear();
      }
    }
  }
}

void PagePool::ReleaseImmediately(Isolate* isolate) {
  std::vector<PageMemory> pages_to_free;
  {
    base::MutexGuard guard(&mutex_);
    const auto it = local_pools_.find(isolate);
    if (it != local_pools_.end()) {
      DCHECK(!it->second.empty());
      pages_to_free = std::move(it->second);
      local_pools_.erase(it);
    }
  }
  pages_to_free.clear();
}

void PagePool::TearDown() {
  DCHECK(local_pools_.empty());
  shared_pool_.clear();
}

size_t PagePool::ReleaseUpTo(InternalTime release_time) {
  std::vector<std::vector<PageMemory>> pages_to_free;
  {
    base::MutexGuard guard(&mutex_);
    std::erase_if(shared_pool_, [&pages_to_free, release_time](auto& entry) {
      if (entry.first <= release_time) {
        pages_to_free.push_back(std::move(entry.second));
        return true;
      }
      return false;
    });
  }

  size_t freed = 0;
  for (auto& pages : pages_to_free) {
    freed += pages.size();
    pages.clear();
  }
  return freed;
}

size_t PagePool::GetCount(Isolate* isolate) const {
  base::MutexGuard guard(&mutex_);
  const auto it = local_pools_.find(isolate);
  if (it != local_pools_.end()) {
    return it->second.size();
  }
  return 0;
}

size_t PagePool::GetSharedCount() const {
  base::MutexGuard guard(&mutex_);
  size_t count = 0;
  for (const auto& entry : shared_pool_) {
    count += entry.second.size();
  }
  return count;
}

size_t PagePool::GetTotalCount() const {
  base::MutexGuard guard(&mutex_);
  size_t count = 0;
  for (const auto& entry : shared_pool_) {
    count += entry.second.size();
  }
  for (const auto& entry : local_pools_) {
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
  local_pools_[isolate].emplace_back(chunk, [](MutablePageMetadata* metadata) {
    MemoryAllocator::DeleteMemoryChunk(metadata);
  });
}

MutablePageMetadata* PagePool::Remove(Isolate* isolate) {
  DCHECK_NOT_NULL(isolate);
  base::MutexGuard guard(&mutex_);

  // Try to get a page from the page pool for the given isolate first.
  auto it = local_pools_.find(isolate);

  if (it == local_pools_.end()) {
    // Pages in this pool will be flushed soon. Take them first.
    if (!shared_pool_.empty()) {
      auto& pages = shared_pool_.back().second;
      if (!pages.empty()) {
        MutablePageMetadata* page = pages.back().release();
        pages.pop_back();
        if (shared_pool_.back().second.empty()) {
          shared_pool_.pop_back();
        }
        return page;
      }
    }

    // Otherwise steal from some other isolate's local pool.
    it = local_pools_.begin();
  }

  if (it != local_pools_.end()) {
    DCHECK(!it->second.empty());
    auto& pages = it->second;
    if (!pages.empty()) {
      MutablePageMetadata* result = pages.back().release();
      pages.pop_back();
      if (it->second.empty()) {
        local_pools_.erase(it);
      }
      return result;
    }
  }

  return nullptr;
}

}  // namespace v8::internal
