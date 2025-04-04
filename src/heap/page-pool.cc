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

MutablePageMetadata* PagePool::PoolsPerKind::TryPop(AllocationSpace id) {
  auto& pages = pages_for_id(id);
  if (pages.empty()) return nullptr;
  MutablePageMetadata* result = pages.back();
  pages.pop_back();
  return result;
}

void PagePool::PoolsPerKind::Push(AllocationSpace id,
                                  MutablePageMetadata* page) {
  pages_for_id(id).push_back(page);
}

size_t PagePool::PoolsPerKind::DeleteAll() {
  size_t result = 0;

  for (MutablePageMetadata* page : regular) {
    MemoryAllocator::DeleteMemoryChunk(page);
    result++;
  }
  for (MutablePageMetadata* page : trusted) {
    MemoryAllocator::DeleteMemoryChunk(page);
    result++;
  }
  for (MutablePageMetadata* page : code) {
    MemoryAllocator::DeleteMemoryChunk(page);
    result++;
  }

  return result;
}

std::vector<MutablePageMetadata*>& PagePool::PoolsPerKind::pages_for_id(
    AllocationSpace id) {
  switch (id) {
    case NEW_SPACE:
    case OLD_SPACE:
    case SHARED_SPACE:
      return regular;
    case TRUSTED_SPACE:
    case SHARED_TRUSTED_SPACE:
      return trusted;
    case CODE_SPACE:
      return code;
    default:
      fprintf(stderr, "AllocationSpace: %s-%d\n", ToString(id), id);
      UNREACHABLE();
  }
}

PagePool::~PagePool() {
  DCHECK(shared_pool_.empty());
  DCHECK(local_pools_.empty());
}

class ReleasePooledChunksTask final : public CancelableTask {
 public:
  ReleasePooledChunksTask(Isolate* isolate, PagePool* pool, size_t id)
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

void PagePool::ReleaseOnTearDown(Isolate* isolate) {
  base::MutexGuard guard(&mutex_);
  auto it = local_pools_.find(isolate);

  size_t id = next_id_++;

  if (it != local_pools_.end()) {
    shared_pool_.push_back(std::make_pair(std::move(it->second), id));
    local_pools_.erase(it);
  }

  // Always post task when there are pages in the shared pool.
  if (!shared_pool_.empty()) {
    auto schedule_task = [this, isolate, id](Isolate* target_isolate) {
      DCHECK_NE(isolate, target_isolate);
      USE(isolate);
      static constexpr base::TimeDelta kReleaseTaskDelayInSeconds =
          base::TimeDelta::FromSeconds(8);
      target_isolate->task_runner()->PostDelayedTask(
          std::make_unique<ReleasePooledChunksTask>(target_isolate, this, id),
          kReleaseTaskDelayInSeconds.InSecondsF());
    };

    if (!isolate->isolate_group()->FindAnotherIsolateLocked(isolate,
                                                            schedule_task)) {
      // No other isolate could be found. Release pooled pages right away.
      for (auto& entry : shared_pool_) {
        entry.first.DeleteAll();
      }
      shared_pool_.clear();
    }
  }
}

void PagePool::ReleaseImmediately(Isolate* isolate) {
  PoolsPerKind pages_to_free;

  {
    base::MutexGuard guard(&mutex_);
    auto it = local_pools_.find(isolate);

    if (it != local_pools_.end()) {
      pages_to_free = std::move(it->second);
      local_pools_.erase(it);
    }
  }

  pages_to_free.DeleteAll();
}

void PagePool::TearDown() {
  DCHECK(local_pools_.empty());

  for (auto& entry : shared_pool_) {
    entry.first.DeleteAll();
  }
  shared_pool_.clear();
}

size_t PagePool::ReleaseUpTo(size_t id) {
  std::vector<PoolsPerKind> groups_to_free;

  {
    base::MutexGuard guard(&mutex_);
    std::erase_if(shared_pool_, [&groups_to_free, id](auto entry) {
      if (entry.second <= id) {
        groups_to_free.push_back(std::move(entry.first));
        return true;
      }

      return false;
    });
  }

  size_t freed = 0;

  for (auto& group : groups_to_free) {
    freed += group.DeleteAll();
  }

  return freed;
}

size_t PagePool::GetCount(Isolate* isolate) const {
  base::MutexGuard guard(&mutex_);
  auto it = local_pools_.find(isolate);
  if (it != local_pools_.end()) {
    return it->second.regular.size();
  }

  return 0;
}

size_t PagePool::GetSharedCount() const {
  base::MutexGuard guard(&mutex_);
  size_t count = 0;

  for (auto& entry : shared_pool_) {
    count += entry.first.regular.size();
  }

  return count;
}

size_t PagePool::GetTotalCount() const {
  base::MutexGuard guard(&mutex_);
  size_t count = 0;

  for (auto& entry : shared_pool_) {
    count += entry.first.regular.size();
  }

  for (auto& entry : local_pools_) {
    count += entry.second.regular.size();
  }

  return count;
}

void PagePool::Add(Isolate* isolate, AllocationSpace id,
                   MutablePageMetadata* chunk) {
  // This method is called only on the main thread and only during the
  // atomic pause so a lock is not needed.
  DCHECK_NOT_NULL(chunk);
  DCHECK_EQ(chunk->size(), PageMetadata::kPageSize);
  DCHECK(!chunk->Chunk()->IsLargePage());
  chunk->ReleaseAllAllocatedMemory();
  base::MutexGuard guard(&mutex_);
  local_pools_[isolate].Push(id, chunk);
}

MutablePageMetadata* PagePool::Remove(Isolate* isolate, AllocationSpace id) {
  base::MutexGuard guard(&mutex_);

  // Try to get a page from the page pool for the given isolate first.
  auto it = local_pools_.find(isolate);

  if (it != local_pools_.end()) {
    PoolsPerKind& pools_per_kind = it->second;

    if (MutablePageMetadata* result = pools_per_kind.TryPop(id)) {
      return result;
    }
  }

  // Pages in this pool will be flushed soon. Take them first.
  for (auto& entry : shared_pool_) {
    if (MutablePageMetadata* result = entry.first.TryPop(id)) {
      return result;
    }
  }

  for (auto& entry : local_pools_) {
    if (MutablePageMetadata* result = entry.second.TryPop(id)) {
      return result;
    }
  }

  return nullptr;
}

}  // namespace internal
}  // namespace v8
