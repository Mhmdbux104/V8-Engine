// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_DEFAULT_JOB_H_
#define V8_HEAP_CPPGC_DEFAULT_JOB_H_

#include <atomic>
#include <map>
#include <memory>
#include <unordered_set>
#include <vector>

#include "include/cppgc/platform.h"
#include "src/base/logging.h"

namespace cppgc {
namespace internal {

template <typename Job>
class DefaultJobFactory {
 public:
  static std::shared_ptr<Job> Create(std::unique_ptr<cppgc::JobTask> job_task) {
    std::shared_ptr<Job> job =
        std::make_shared<Job>(typename Job::Key(), std::move(job_task));
    job->NotifyConcurrencyIncrease();
    return job;
  }
};

template <typename Thread>
class DefaultJobImpl {
 public:
  class JobDelegate;
  class JobHandle;

  class Key {
   private:
    Key() {}

    template <typename Job>
    friend class DefaultJobFactory;
  };

  explicit DefaultJobImpl(Key, std::unique_ptr<cppgc::JobTask> job_task)
      : job_task_(std::move(job_task)) {}

  void NotifyConcurrencyIncrease();

  void Join() {
    for (std::shared_ptr<Thread> thread : job_threads_)
      if (thread->joinable()) thread->join();
    job_threads_.clear();
    is_cancelled_.store(true, std::memory_order_relaxed);
  }

  void Cancel() {
    is_cancelled_.store(true, std::memory_order_relaxed);
    Join();
  }

  bool IsCompleted() { return !IsRunning(); }
  bool IsRunning() {
    FilterJobThreads();
    return !job_threads_.empty();
  }

  bool IsCancelled() { return is_cancelled_.load(std::memory_order_relaxed); }

 protected:
  virtual std::shared_ptr<Thread> CreateThread(DefaultJobImpl*, uint8_t) = 0;

  // Removes terminated threads from the |job_threads_| vector.
  void FilterJobThreads() {
    job_threads_.erase(
        std::remove_if(job_threads_.begin(), job_threads_.end(),
                       [&](const std::shared_ptr<Thread>& thread) {
                         return !thread->joinable();
                       }),
        job_threads_.end());
  }

  std::vector<uint8_t> ComputeAvailableIds(size_t max_threads) {
    std::unordered_set<uint8_t> used_ids;
    for (std::shared_ptr<Thread> thread : job_threads_) {
      used_ids.insert(thread->job_thread_id());
    }
    std::vector<uint8_t> available_ids;
    for (uint8_t id = 0; id < max_threads; ++id) {
      if (used_ids.find(id) == used_ids.end()) {
        available_ids.push_back(id);
      }
    }
    return available_ids;
  }

  std::unique_ptr<cppgc::JobTask> job_task_;
  std::vector<std::shared_ptr<Thread>> job_threads_;
  std::atomic<bool> is_cancelled_{false};
};

template <typename Thread>
class DefaultJobImpl<Thread>::JobDelegate final : public cppgc::JobDelegate {
 public:
  explicit JobDelegate(DefaultJobImpl* job, uint8_t id)
      : job_(job), job_thread_id_(id) {}
  bool ShouldYield() override { return job_->IsCancelled(); }
  void NotifyConcurrencyIncrease() override {
    job_->NotifyConcurrencyIncrease();
  }
  uint8_t GetTaskId() override { return job_thread_id_; }

 private:
  DefaultJobImpl* const job_;
  const uint8_t job_thread_id_;
};

template <typename Thread>
void DefaultJobImpl<Thread>::NotifyConcurrencyIncrease() {
  DCHECK(!IsCancelled());
  FilterJobThreads();
  static const size_t kMaxThreads = Thread::GetMaxSupportedConcurrency();
  size_t max_threads =
      std::min(kMaxThreads, job_task_->GetMaxConcurrency(job_threads_.size()));
  if (job_threads_.size() >= max_threads) return;
  DCHECK_LE(max_threads, std::numeric_limits<uint8_t>::max());
  std::vector<uint8_t> available_ids = ComputeAvailableIds(max_threads);
  DCHECK_LE(max_threads - job_threads_.size(), available_ids.size());
  while (job_threads_.size() < max_threads) {
    uint8_t job_thread_id = available_ids.back();
    available_ids.pop_back();
    std::shared_ptr<Thread> thread = CreateThread(this, job_thread_id);
    job_threads_.push_back(thread);
  }
}

template <typename Thread>
class DefaultJobImpl<Thread>::JobHandle final : public cppgc::JobHandle {
 public:
  explicit JobHandle(std::shared_ptr<DefaultJobImpl> job)
      : job_(std::move(job)) {
    DCHECK_NOT_NULL(job_);
  }

  void NotifyConcurrencyIncrease() override {
    job_->NotifyConcurrencyIncrease();
  }
  void Join() override { job_->Join(); }
  void Cancel() override { job_->Cancel(); }
  bool IsCompleted() override { return job_->IsCompleted(); }
  bool IsRunning() override { return job_->IsRunning(); }

 private:
  std::shared_ptr<DefaultJobImpl> job_;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_DEFAULT_JOB_H_
