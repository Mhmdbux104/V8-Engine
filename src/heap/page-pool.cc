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
  DCHECK(shared_zone_pool_.empty());
  DCHECK(local_pools_.empty());
  DCHECK(local_zone_pools_.empty());
}

PagePool::PageMemory::~PageMemory() {
  if (mutable_page_metadata_) {
    MemoryAllocator::DeleteMemoryChunk(mutable_page_metadata_);
  }
}

PagePool::PageMemory& PagePool::PageMemory::operator=(PageMemory&& other)
    V8_NOEXCEPT {
  if (mutable_page_metadata_) {
    MemoryAllocator::DeleteMemoryChunk(mutable_page_metadata_);
  }
  mutable_page_metadata_ = other.mutable_page_metadata_;
  other.mutable_page_metadata_ = nullptr;
  return *this;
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
    base::MutexGuard page_guard(&page_mutex_);
    auto pages_it = local_pools_.find(isolate);
    if (pages_it != local_pools_.end()) {
      DCHECK(!pages_it->second.empty());
      shared_pool_.push_back(std::make_pair(time, std::move(pages_it->second)));
      local_pools_.erase(pages_it);
    }
    shared_pool_populated = !shared_pool_.empty();
  }
  bool shared_zone_pool_populated = false;
  {
    base::MutexGuard zone_guard(&zone_mutex_);
    auto zones_it = local_zone_pools_.find(isolate);
    if (zones_it != local_zone_pools_.end()) {
      DCHECK(!zones_it->second.empty());
      shared_zone_pool_.push_back(
          std::make_pair(time, std::move(zones_it->second)));
      local_zone_pools_.erase(zones_it);
    }
    shared_zone_pool_populated = !shared_zone_pool_.empty();
  }

  // Always post task when there are pages in the shared pool.
  if (shared_pool_populated || shared_zone_pool_populated) {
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
      {
        base::MutexGuard page_guard(&page_mutex_);
        shared_pool_.clear();
      }
      {
        base::MutexGuard zone_guard(&zone_mutex_);
        shared_zone_pool_.clear();
      }
    }
  }
}

void PagePool::ReleaseImmediately(Isolate* isolate) {
  std::vector<PageMemory> pages_to_free;
  std::vector<VirtualMemory> zone_reservations_to_free;
  {
    base::MutexGuard page_guard(&page_mutex_);
    const auto pages_it = local_pools_.find(isolate);
    if (pages_it != local_pools_.end()) {
      DCHECK(!pages_it->second.empty());
      pages_to_free = std::move(pages_it->second);
      local_pools_.erase(pages_it);
    }
  }
  {
    base::MutexGuard zone_guard(&zone_mutex_);
    const auto zones_it = local_zone_pools_.find(isolate);
    if (zones_it != local_zone_pools_.end()) {
      DCHECK(!zones_it->second.empty());
      zone_reservations_to_free = std::move(zones_it->second);
      local_zone_pools_.erase(zones_it);
    }
  }
  pages_to_free.clear();
  zone_reservations_to_free.clear();
}

void PagePool::TearDown() {
  DCHECK(local_pools_.empty());
  DCHECK(local_zone_pools_.empty());
  shared_pool_.clear();
  shared_zone_pool_.clear();
}

size_t PagePool::ReleaseUpTo(InternalTime time) {
  std::vector<std::vector<PageMemory>> pages_to_free;
  std::vector<std::vector<VirtualMemory>> zones_to_free;
  {
    base::MutexGuard page_guard(&page_mutex_);
    std::erase_if(shared_pool_, [&pages_to_free, time](auto& entry) {
      if (entry.first <= time) {
        pages_to_free.push_back(std::move(entry.second));
        return true;
      }
      return false;
    });
  }
  {
    base::MutexGuard zone_guard(&zone_mutex_);
    std::erase_if(shared_zone_pool_, [&zones_to_free, time](auto& entry) {
      if (entry.first <= time) {
        zones_to_free.push_back(std::move(entry.second));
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
  zones_to_free.clear();

  return freed;
}

size_t PagePool::GetCount(Isolate* isolate) const {
  base::MutexGuard page_guard(&page_mutex_);
  auto it = local_pools_.find(isolate);
  if (it != local_pools_.end()) {
    return it->second.size();
  }

  return 0;
}

size_t PagePool::GetSharedCount() const {
  base::MutexGuard page_guard(&page_mutex_);
  size_t count = 0;

  for (auto& entry : shared_pool_) {
    count += entry.second.size();
  }

  return count;
}

size_t PagePool::GetTotalCount() const {
  base::MutexGuard page_guard(&page_mutex_);
  size_t count = 0;

  for (auto& entry : shared_pool_) {
    count += entry.second.size();
  }

  for (auto& entry : local_pools_) {
    count += entry.second.size();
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
  base::MutexGuard page_guard(&page_mutex_);
  local_pools_[isolate].emplace_back(chunk);
}

MutablePageMetadata* PagePool::Remove(Isolate* isolate) {
  DCHECK_NOT_NULL(isolate);
  base::MutexGuard page_guard(&page_mutex_);

  // Try to get a page from the page pool for the given isolate first.
  auto it = local_pools_.find(isolate);

  if (it == local_pools_.end()) {
    // Pages in this pool will be flushed soon. Take them first.
    if (!shared_pool_.empty()) {
      auto& pages = shared_pool_.back().second;
      if (!pages.empty()) {
        MutablePageMetadata* page = pages.back().Take();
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
      MutablePageMetadata* result = pages.back().Take();
      pages.pop_back();
      if (it->second.empty()) {
        local_pools_.erase(it);
      }
      return result;
    }
  }

  return nullptr;
}

void PagePool::AddZoneReservation(Isolate* isolate,
                                  VirtualMemory zone_reservation) {
  DCHECK_NOT_NULL(isolate);
  base::MutexGuard zone_guard(&zone_mutex_);
  local_zone_pools_[isolate].emplace_back(std::move(zone_reservation));
}

std::optional<VirtualMemory> PagePool::RemoveZoneReservation(Isolate* isolate) {
  DCHECK_NOT_NULL(isolate);
  base::MutexGuard zone_guard(&zone_mutex_);

  // Try to get a page from the page pool for the given isolate first.
  auto it = local_zone_pools_.find(isolate);

  if (it == local_zone_pools_.end()) {
    // Pages in this pool will be flushed soon. Take them first.
    if (!shared_zone_pool_.empty()) {
      auto& reservations = shared_zone_pool_.back().second;
      if (!reservations.empty()) {
        VirtualMemory reservation = std::move(reservations.back());
        reservations.pop_back();
        if (shared_zone_pool_.back().second.empty()) {
          shared_zone_pool_.pop_back();
        }
        return {std::move(reservation)};
      }
    }

    // Otherwise steal from some other isolate's local pool.
    it = local_zone_pools_.begin();
  }

  if (it != local_zone_pools_.end()) {
    DCHECK(!it->second.empty());
    std::vector<VirtualMemory>& reservations = it->second;
    if (!reservations.empty()) {
      VirtualMemory reservation = std::move(reservations.back());
      reservations.pop_back();
      if (it->second.empty()) {
        local_zone_pools_.erase(it);
      }
      return {std::move(reservation)};
    }
  }

  return std::nullopt;
}

}  // namespace internal
}  // namespace v8
