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
#include "src/base/platform/mutex.h"
#include "src/base/sys-info.h"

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

  DefaultJobImpl(Key, std::unique_ptr<cppgc::JobTask> job_task)
      : job_task_(std::move(job_task)) {}

  ~DefaultJobImpl() {
    Cancel();
    {
      v8::base::MutexGuard guard(&active_threads_lock_);
      DCHECK_EQ(0, active_threads_);
    }
  }

  void NotifyConcurrencyIncrease();

  void Join() {
    if (IsJoined()) return;
    {
      v8::base::MutexGuard guard(&active_threads_lock_);
      ++max_supported_threads_;
    }
    if (ComputeNumUnusedThreads() > 0) {
      {
        v8::base::MutexGuard guard(&active_threads_lock_);
        ++active_threads_;
      }
      RunJobTask(true);
    }
    WaitOnAllThreads();
  }

  void Cancel() {
    CancelAndDetach();
    WaitOnAllThreads();
  }

  void CancelAndDetach() {
    is_cancelled_.store(true, std::memory_order_relaxed);
  }

  bool IsCompleted() {
    v8::base::MutexGuard guard(&active_threads_lock_);
    return (active_threads_ == 0) &&
           (job_task_->GetMaxConcurrency(active_threads_) == 0);
  }
  bool IsRunning() { return !is_joined_.load(std::memory_order_relaxed); }

  void RunJobTask(bool is_joining_thread = false) {
    DCHECK_NOT_NULL(job_task_);
    JobDelegate delegate(this, is_joining_thread);
    job_task_->Run(&delegate);
    {
      v8::base::MutexGuard guard(&active_threads_lock_);
      --active_threads_;
    }
  }

 protected:
  virtual std::shared_ptr<Thread> CreateThread(DefaultJobImpl*) = 0;

  void WaitOnAllThreads() {
    for (std::shared_ptr<Thread>& thread : job_threads_) thread->Join();
    job_threads_.clear();
    is_joined_.store(true, std::memory_order_relaxed);
  }

  bool IsCancelled() const {
    return is_cancelled_.load(std::memory_order_relaxed);
  }
  bool IsJoined() const { return is_joined_.load(std::memory_order_relaxed); }

  void GuaranteeAvailableIds(size_t max_threads) {
    if (max_threads <= available_ids_count_) return;
    v8::base::MutexGuard guard(&ids_lock_);
    while (available_ids_count_ < max_threads) {
      available_ids_.push_back(available_ids_count_++);
    }
  }

  size_t ComputeNumUnusedThreads() {
    size_t current_active_threads;
    size_t max_threads;
    {
      v8::base::MutexGuard guard(&active_threads_lock_);
      current_active_threads = active_threads_;
      max_threads =
          std::min(max_supported_threads_,
                   job_task_->GetMaxConcurrency(current_active_threads));
    }
    if (current_active_threads == 0) {
      job_threads_.clear();
    }
    if (current_active_threads >= max_threads) return 0;
    DCHECK_LT(max_threads, std::numeric_limits<uint8_t>::max());
    GuaranteeAvailableIds(max_threads);
    return max_threads - current_active_threads;
  }

  std::unique_ptr<cppgc::JobTask> job_task_;
  std::vector<std::shared_ptr<Thread>> job_threads_;
  std::atomic_bool is_cancelled_{false};
  std::atomic_bool is_joined_{false};
  size_t max_supported_threads_ = v8::base::SysInfo::NumberOfProcessors() - 1;

  // Active threads accounting.
  v8::base::Mutex active_threads_lock_;
  size_t active_threads_ = 0;

  // Task id management.
  v8::base::Mutex ids_lock_;
  std::vector<uint8_t> available_ids_;
  size_t available_ids_count_ = 0;
};

template <typename Thread>
class DefaultJobImpl<Thread>::JobDelegate final : public cppgc::JobDelegate {
 public:
  explicit JobDelegate(DefaultJobImpl* job, bool is_joining_thread = false)
      : job_(job), is_joining_thread_(is_joining_thread) {}
  ~JobDelegate() { ReleaseTaskId(); }
  bool ShouldYield() override {
    DCHECK(!job_->IsJoined());
    return job_->IsCancelled();
  }
  void NotifyConcurrencyIncrease() override {
    job_->NotifyConcurrencyIncrease();
  }
  uint8_t GetTaskId() override {
    AcquireTaskId();
    return job_thread_id_;
  }
  bool IsJoiningThread() const override { return is_joining_thread_; }

 private:
  void AcquireTaskId() {
    if (job_thread_id_ != kInvalidTaskId) return;
    v8::base::MutexGuard guard(&job_->ids_lock_);
    DCHECK(!job_->available_ids_.empty());
    job_thread_id_ = job_->available_ids_.back();
    DCHECK_NE(kInvalidTaskId, job_thread_id_);
    job_->available_ids_.pop_back();
  }
  void ReleaseTaskId() {
    if (job_thread_id_ == kInvalidTaskId) return;
    v8::base::MutexGuard guard(&job_->ids_lock_);
    job_->available_ids_.push_back(job_thread_id_);
  }

  DefaultJobImpl* const job_;
  const bool is_joining_thread_;
  static constexpr uint8_t kInvalidTaskId = std::numeric_limits<uint8_t>::max();
  uint8_t job_thread_id_ = kInvalidTaskId;
};

template <typename Thread>
void DefaultJobImpl<Thread>::NotifyConcurrencyIncrease() {
  DCHECK(!IsCancelled());
  DCHECK(!IsJoined());
  size_t new_threads = ComputeNumUnusedThreads();
  {
    v8::base::MutexGuard guard(&active_threads_lock_);
    active_threads_ += new_threads;
  }
  for (; new_threads > 0; --new_threads) {
    std::shared_ptr<Thread> thread = CreateThread(this);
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
  ~JobHandle() {
    if (job_) DCHECK(job_->IsJoined());
  }

  void NotifyConcurrencyIncrease() override {
    job_->NotifyConcurrencyIncrease();
  }
  void Join() override { job_->Join(); }
  void Cancel() override { job_->Cancel(); }
  void CancelAndDetach() override { job_->CancelAndDetach(); }
  bool IsCompleted() override { return job_->IsCompleted(); }
  bool IsRunning() override { return job_->IsRunning(); }

 private:
  std::shared_ptr<DefaultJobImpl> job_;
};

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_DEFAULT_JOB_H_
