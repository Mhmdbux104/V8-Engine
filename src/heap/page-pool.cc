// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/page-pool.h"

#include "src/heap/memory-allocator.h"
#include "src/heap/mutable-page-metadata.h"

namespace v8 {
namespace internal {

PagePool::~PagePool() {
  DCHECK(shared_pool_.empty());
  DCHECK(local_pools.empty());
}

class ReleasePooledChunksTask : public Task {
 public:
  explicit ReleasePooledChunksTask(PagePool* pool, size_t id)
      : pool_(pool), id_(id) {}

  ~ReleasePooledChunksTask() override = default;
  ReleasePooledChunksTask(const ReleasePooledChunksTask&) = delete;
  ReleasePooledChunksTask& operator=(const ReleasePooledChunksTask&) = delete;

 private:
  void Run() override { pool_->ReleaseUpTo(id_); }

  PagePool* const pool_;
  const size_t id_;
};

void PagePool::ReleaseDelayed(Isolate* isolate, TaskRunner* runner) {
  DCHECK_NOT_NULL(runner);
  ReleaseIsolate(isolate, runner);
}

void PagePool::ReleaseImmediately(Isolate* isolate) {
  ReleaseIsolate(isolate, nullptr);
}

void PagePool::ReleaseIsolate(Isolate* isolate, TaskRunner* runner) {
  base::MutexGuard guard(&mutex_);
  auto it = local_pools.find(isolate);

  if (it != local_pools.end()) {
    if (runner) {
      size_t id = next_id_++;

      for (MutablePageMetadata* page : it->second) {
        shared_pool_.push_back(std::make_pair(page, id));
      }

      static constexpr double kReleaseTaskDelayInSeconds = 3.0;
      runner->PostDelayedTask(
          std::make_unique<ReleasePooledChunksTask>(this, id),
          kReleaseTaskDelayInSeconds);
    } else {
      for (MutablePageMetadata* page : it->second) {
        MemoryAllocator::DeleteMemoryChunk(page);
      }
    }
    local_pools.erase(it);
  }
}

void PagePool::ReleaseAll() {
  base::MutexGuard guard(&mutex_);
  for (auto entry : local_pools) {
    for (MutablePageMetadata* page : entry.second) {
      MemoryAllocator::DeleteMemoryChunk(page);
    }
  }
  local_pools.clear();

  for (auto entry : shared_pool_) {
    MemoryAllocator::DeleteMemoryChunk(entry.first);
  }
  shared_pool_.clear();
}

void PagePool::ReleaseUpTo(size_t id) {
  std::erase_if(shared_pool_, [id](auto entry) {
    if (entry.second <= id) {
      MemoryAllocator::DeleteMemoryChunk(entry.first);
      return true;
    }

    return false;
  });
}

size_t PagePool::Count(Isolate* isolate) const {
  base::MutexGuard guard(&mutex_);
  auto it = local_pools.find(isolate);
  if (it != local_pools.end()) {
    return it->second.size();
  }

  return 0;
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

MutablePageMetadata* PagePool::Get(Isolate* isolate) {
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
