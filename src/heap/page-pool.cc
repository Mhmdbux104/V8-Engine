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
  DCHECK(local_pools_.empty());
}

class PagePool::ReleasePooledChunksTask final : public CancelableTask {
 public:
  ReleasePooledChunksTask(Isolate* isolate, PagePool* pool, size_t id)
      : CancelableTask(isolate), isolate_(isolate), pool_(pool), id_(id) {}

  ~ReleasePooledChunksTask() override = default;
  ReleasePooledChunksTask(const ReleasePooledChunksTask&) = delete;
  ReleasePooledChunksTask& operator=(const ReleasePooledChunksTask&) = delete;

 private:
  void RunInternal() override {
    const size_t count = pool_->ReleaseUpTo(id_);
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
  const InternalTime time = next_time_.fetch_add(1, std::memory_order_relaxed);
  bool shared_pool_populated = false;

  {
    base::MutexGuard guard(&mutex_);
    const auto pool_it = local_pools_.find(isolate);
    if (pool_it != local_pools_.end()) {
      DCHECK(!pool_it->second.empty());
      shared_pool_.push_back(std::make_pair(time, std::move(pool_it->second)));
      local_pools_.erase(pool_it);
    }
    shared_pool_populated = !shared_pool_.empty();
  }

  // Always post task when there are pages in the shared pool.
  if (shared_pool_populated) {
    auto schedule_task = [this, isolate, time](Isolate* target_isolate) {
      DCHECK_NE(isolate, target_isolate);
      USE(isolate);
      static constexpr base::TimeDelta kReleaseTaskDelayInSeconds =
          base::TimeDelta::FromSeconds(8);
      target_isolate->task_runner()->PostDelayedTask(
          std::make_unique<ReleasePooledChunksTask>(target_isolate, this, time),
          kReleaseTaskDelayInSeconds.InSecondsF());
    };

    if (!isolate->isolate_group()->FindAnotherIsolateLocked(isolate,
                                                            schedule_task)) {
      // No other isolate could be found. Release pooled pages right away.
      base::MutexGuard guard(&mutex_);
      shared_pool_.clear();
    }
  }
}

void PagePool::ReleaseImmediately(Isolate* isolate) {
  PoolMemory pool_memory_to_free;
  {
    base::MutexGuard guard(&mutex_);
    const auto pool_it = local_pools_.find(isolate);
    if (pool_it != local_pools_.end()) {
      DCHECK(!pool_it->second.empty());
      pool_memory_to_free = std::move(pool_it->second);
      local_pools_.erase(pool_it);
    }
  }
}

void PagePool::TearDown() {
  DCHECK(local_pools_.empty());
  shared_pool_.clear();
}

size_t PagePool::ReleaseUpTo(InternalTime time) {
  std::vector<PoolMemory> pool_memory_to_free;
  {
    base::MutexGuard guard(&mutex_);
    std::erase_if(shared_pool_, [&pool_memory_to_free, time](auto& entry) {
      if (entry.first <= time) {
        pool_memory_to_free.push_back(std::move(entry.second));
        return true;
      }
      return false;
    });
  }

  size_t freed = 0;
  for (auto& pool_it : pool_memory_to_free) {
    freed += pool_it.pages.size();
  }

  return freed;
}

size_t PagePool::GetCount(Isolate* isolate) const {
  base::MutexGuard guard(&mutex_);
  auto it = local_pools_.find(isolate);
  if (it != local_pools_.end()) {
    return it->second.pages.size();
  }

  return 0;
}

size_t PagePool::GetSharedCount() const {
  base::MutexGuard guard(&mutex_);
  size_t count = 0;

  for (auto& entry : shared_pool_) {
    count += entry.second.pages.size();
  }

  return count;
}

size_t PagePool::GetTotalCount() const {
  base::MutexGuard guard(&mutex_);
  size_t count = 0;

  for (auto& entry : shared_pool_) {
    count += entry.second.pages.size();
  }

  for (auto& entry : local_pools_) {
    count += entry.second.pages.size();
  }

  return count;
}

void PagePool::Add(Isolate* isolate, MutablePageMetadata* chunk) {
  DCHECK_NOT_NULL(isolate);
  // This method is called only on the main thread and only during the
  // atomic pause so a lock is not needed.
  DCHECK_NOT_NULL(chunk);
  DCHECK_EQ(chunk->size(), PageMetadata::kPageSize);
  DCHECK(!chunk->Chunk()->IsLargePage());
  DCHECK(!chunk->Chunk()->IsTrusted());
  DCHECK_NE(chunk->Chunk()->executable(), EXECUTABLE);
  chunk->ReleaseAllAllocatedMemory();
  base::MutexGuard guard(&mutex_);
  local_pools_[isolate].pages.emplace_back(
      chunk, [](MutablePageMetadata* metadata) {
        MemoryAllocator::DeleteMemoryChunk(metadata);
      });
}

MutablePageMetadata* PagePool::Remove(Isolate* isolate) {
  DCHECK_NOT_NULL(isolate);
  base::MutexGuard guard(&mutex_);

  // First, try the local isolate.
  auto it = local_pools_.find(isolate);
  if (it != local_pools_.end()) {
    auto& pages = it->second.pages;
    if (!pages.empty()) {
      auto* page = pages.back().release();
      pages.pop_back();
      if (it->second.empty()) {
        local_pools_.erase(it);
      }
      return page;
    }
  }

  // Try the shared pool as it will be flushed soon.
  for (auto& entry : shared_pool_) {
    auto& pages = entry.second.pages;
    if (!pages.empty()) {
      auto* page = pages.back().release();
      pages.pop_back();
      // No need to remove the entry for the shared pool as it will be flushed
      // anyways.
      return page;
    }
  }

  // Steal from some other Isolate.
  for (auto& entry : local_pools_) {
    auto& pages = entry.second.pages;
    if (!pages.empty()) {
      auto* page = pages.back().release();
      pages.pop_back();
      if (entry.second.empty()) {
        local_pools_.erase(entry.first);
      }
      return page;
    }
  }

  return nullptr;
}

void PagePool::AddZoneReservation(Isolate* isolate,
                                  VirtualMemory zone_reservation) {
  DCHECK_NOT_NULL(isolate);
  base::MutexGuard guard(&mutex_);
  local_pools_[isolate].zone_reservations.emplace_back(
      std::move(zone_reservation));
}

std::optional<VirtualMemory> PagePool::RemoveZoneReservation(Isolate* isolate) {
  DCHECK_NOT_NULL(isolate);
  base::MutexGuard guard(&mutex_);

  // First, try the local isolate.
  auto it = local_pools_.find(isolate);
  if (it != local_pools_.end()) {
    auto& zone_reservations = it->second.zone_reservations;
    if (!zone_reservations.empty()) {
      auto zone_reservation = std::move(zone_reservations.back());
      zone_reservations.pop_back();
      if (it->second.empty()) {
        local_pools_.erase(it);
      }
      return zone_reservation;
    }
  }

  // Try the shared pool as it will be flushed soon.
  for (auto& entry : shared_pool_) {
    auto& zone_reservations = entry.second.zone_reservations;
    if (!zone_reservations.empty()) {
      auto zone_reservation = std::move(zone_reservations.back());
      zone_reservations.pop_back();
      // No need to remove the entry for the shared pool as it will be flushed
      // anyways.
      return zone_reservation;
    }
  }

  // Steal from some other Isolate.
  for (auto& entry : local_pools_) {
    auto& zone_reservations = entry.second.zone_reservations;
    if (!zone_reservations.empty()) {
      auto zone_reservation = std::move(zone_reservations.back());
      zone_reservations.pop_back();
      if (entry.second.empty()) {
        local_pools_.erase(entry.first);
      }
      return zone_reservation;
    }
  }

  return std::nullopt;
}

}  // namespace internal
}  // namespace v8
