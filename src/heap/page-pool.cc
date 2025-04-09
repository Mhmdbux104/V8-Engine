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
  // DCHECK(local_pools_.empty());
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
  base::MutexGuard guard(&mutex_);
  auto it = local_pools_.find(isolate);

  const InternalTime time = next_time_++;

  if (it != local_pools_.end()) {
    DCHECK(!it->second.pages.empty());
    shared_pool_.push_back(std::make_pair(time, std::move(it->second)));
    local_pools_.erase(it);
  }

  // Always post task when there are pages in the shared pool.
  if (!shared_pool_.empty()) {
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
      for (auto& entry : shared_pool_) {
        for (auto* page : entry.second.pages) {
          MemoryAllocator::DeleteMemoryChunk(page);
        }
        entry.second.zone_reservations.clear();
      }
      shared_pool_.clear();
    }
  }
}

void PagePool::ReleaseImmediately(Isolate* isolate) {
  PoolData pool_data_to_free;
  {
    base::MutexGuard guard(&mutex_);
    const auto it = local_pools_.find(isolate);
    if (it != local_pools_.end()) {
      DCHECK(!it->second.pages.empty() ||
             !it->second.zone_reservations.empty());
      pool_data_to_free = std::move(it->second);
      local_pools_.erase(it);
    }
  }
  for (MutablePageMetadata* page : pool_data_to_free.pages) {
    MemoryAllocator::DeleteMemoryChunk(page);
  }
  pool_data_to_free.zone_reservations.clear();
}

void PagePool::TearDown() {
  // DCHECK(local_pools_.empty());

  for (auto& entry : shared_pool_) {
    for (auto* page : entry.second.pages) {
      MemoryAllocator::DeleteMemoryChunk(page);
    }
    entry.second.zone_reservations.clear();
  }
  shared_pool_.clear();
}

size_t PagePool::ReleaseUpTo(InternalTime time) {
  std::vector<PoolData> pool_data_to_free;

  {
    base::MutexGuard guard(&mutex_);
    std::erase_if(shared_pool_, [&pool_data_to_free, time](auto& entry) {
      if (entry.first <= time) {
        pool_data_to_free.push_back(std::move(entry.second));
        return true;
      }
      return false;
    });
  }

  size_t freed = 0;
  for (auto& pool_data : pool_data_to_free) {
    for (auto* page : pool_data.pages) {
      MemoryAllocator::DeleteMemoryChunk(page);
      ++freed;
    }
    pool_data.zone_reservations.clear();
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
  // This method is called only on the main thread and only during the
  // atomic pause so a lock is not needed.
  DCHECK_NOT_NULL(chunk);
  DCHECK_EQ(chunk->size(), PageMetadata::kPageSize);
  DCHECK(!chunk->Chunk()->IsLargePage());
  DCHECK(!chunk->Chunk()->IsTrusted());
  DCHECK_NE(chunk->Chunk()->executable(), EXECUTABLE);
  chunk->ReleaseAllAllocatedMemory();
  base::MutexGuard guard(&mutex_);
  local_pools_[isolate].pages.push_back(chunk);
}

MutablePageMetadata* PagePool::Remove(Isolate* isolate) {
  base::MutexGuard guard(&mutex_);

  // Try to get a page from the page pool for the given isolate first.
  auto it = local_pools_.find(isolate);

  if (it == local_pools_.end()) {
    // Pages in this pool will be flushed soon. Take them first.
    if (!shared_pool_.empty()) {
      auto& pages = shared_pool_.back().second.pages;
      if (!pages.empty()) {
        MutablePageMetadata* page = pages.back();
        pages.pop_back();
        if (pages.empty() &&
            shared_pool_.back().second.zone_reservations.empty()) {
          shared_pool_.pop_back();
        }
        return page;
      }
    }

    // Otherwise steal from some other isolate's local pool.
    it = local_pools_.begin();
  }

  if (it != local_pools_.end()) {
    DCHECK(!it->second.pages.empty() || !it->second.zone_reservations.empty());
    std::vector<MutablePageMetadata*>& pages = it->second.pages;
    if (!pages.empty()) {
      MutablePageMetadata* result = pages.back();
      pages.pop_back();
      if (pages.empty() && it->second.zone_reservations.empty()) {
        local_pools_.erase(it);
      }
      return result;
    }
  }

  return nullptr;
}

void PagePool::AddZoneReservation(Isolate* isolate,
                                  VirtualMemory zone_reservation) {
  base::MutexGuard guard(&mutex_);
  local_pools_[isolate].zone_reservations.emplace_back(
      std::move(zone_reservation));
}

std::optional<VirtualMemory> PagePool::RemoveZoneReservation(Isolate* isolate) {
  base::MutexGuard guard(&mutex_);

  // Try to get a page from the page pool for the given isolate first.
  auto it = local_pools_.find(isolate);

  if (it == local_pools_.end()) {
    // Pages in this pool will be flushed soon. Take them first.
    if (!shared_pool_.empty()) {
      auto& reservations = shared_pool_.back().second.zone_reservations;
      if (!reservations.empty()) {
        VirtualMemory reservation = std::move(reservations.back());
        reservations.pop_back();
        if (reservations.empty() && shared_pool_.back().second.pages.empty()) {
          shared_pool_.pop_back();
        }
        return {std::move(reservation)};
      }
    }

    // Otherwise steal from some other isolate's local pool.
    it = local_pools_.begin();
  }

  if (it != local_pools_.end()) {
    DCHECK(!it->second.pages.empty() || !it->second.zone_reservations.empty());
    std::vector<VirtualMemory>& reservations = it->second.zone_reservations;
    if (!reservations.empty()) {
      VirtualMemory reservation = std::move(reservations.back());
      reservations.pop_back();
      if (reservations.empty() && it->second.pages.empty()) {
        local_pools_.erase(it);
      }
      return {std::move(reservation)};
    }
  }

  return std::nullopt;
}

}  // namespace internal
}  // namespace v8
