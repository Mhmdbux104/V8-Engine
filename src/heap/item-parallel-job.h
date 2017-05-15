// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_ITEM_PARALLEL_JOB_
#define V8_HEAP_ITEM_PARALLEL_JOB_

#include "src/base/platform/semaphore.h"
#include "src/cancelable-task.h"
#include "src/v8.h"

namespace v8 {
namespace internal {

class Isolate;

class ItemParallelJob {
 public:
  class Task;

  class Item {
   public:
    Item() : state_(kAvailable), next_(nullptr) {}
    void MarkFinished() { CHECK(state_.TrySetValue(kProcessing, kFinished)); }

   private:
    enum ProcessingState { kAvailable, kProcessing, kFinished };

    base::AtomicValue<ProcessingState> state_;
    Item* next_;

    friend class ItemParallelJob;
    friend class ItemParallelJob::Task;

    DISALLOW_COPY_AND_ASSIGN(Item);
  };

  class Task : public CancelableTask {
   public:
    explicit Task(Isolate* isolate)
        : CancelableTask(isolate),
          next_(nullptr),
          items_(nullptr),
          current_item_(nullptr),
          anchor_item_(nullptr),
          on_finish_(nullptr) {}

    virtual void RunInParallel() = 0;

   protected:
    template <class ItemType>
    ItemType* GetItem() {
      DCHECK_NOT_NULL(current_item_);
      while (current_item_ != anchor_item_) {
        if (current_item_->state_.TrySetValue(Item::kAvailable,
                                              Item::kProcessing)) {
          Item* tmp = current_item_;
          current_item_ = current_item_->next_;
          return static_cast<ItemType*>(tmp);
        }
      }
      return nullptr;
    }

   private:
    void SetupInternal(base::Semaphore* on_finish, Item* items,
                       size_t start_index) {
      on_finish_ = on_finish;
      items_ = items;
      current_item_ = items;
      size_t skip = start_index;
      while (skip-- > 0) {
        current_item_ = current_item_->next_;
        if (skip == 1) {
          anchor_item_ = current_item_;
        }
      }
    }

    // We don't allow overriding this method any further.
    void RunInternal() final {
      RunInParallel();
      on_finish_->Signal();
    }

    Task* next_;
    Item* items_;
    Item* current_item_;
    Item* anchor_item_;
    base::Semaphore* on_finish_;

    friend class ItemParallelJob;
    friend class Item;

    DISALLOW_COPY_AND_ASSIGN(Task);
  };

  ItemParallelJob(CancelableTaskManager* cancelable_task_manager,
                  base::Semaphore* pending_tasks)
      : items_(nullptr),
        tasks_(nullptr),
        num_items_(0),
        num_tasks_(0),
        cancelable_task_manager_(cancelable_task_manager),
        pending_tasks_(pending_tasks) {}

  ~ItemParallelJob() {
    for (Item* item = items_; item != nullptr;) {
      DCHECK(item->state_.Value() == kFinished);
      Item* tmp = item;
      item = item->next_;
      delete tmp;
    }
  }

  // Adds a task to the job. Ownership is transfered to the job.
  void AddTask(Task* task) {
    task->next_ = tasks_;
    tasks_ = task;
    num_tasks_++;
  }

  // Adds an item to the job. Ownership is transfered to the job.
  void AddItem(Item* item) {
    item->next_ = items_;
    items_ = item;
    num_items_++;
  }

  void Run() {
    DCHECK_NOT_NULL(tasks_);
    DCHECK_GE(num_tasks_, 0);
    const size_t items_per_task = (num_items_ + num_tasks_ - 1) / num_tasks_;
    uint32_t* task_ids = new uint32_t[num_tasks_];
    size_t start_index = 0;
    Task* main_task = nullptr;
    Task* task = tasks_;
    for (size_t i = 0; i < num_tasks_; i++, start_index += items_per_task) {
      if (start_index >= num_items_) {
        start_index -= num_items_;
      }
      task->SetupInternal(pending_tasks_, items_, start_index);
      task_ids[i] = task->id();
      if (i > 0) {
        V8::GetCurrentPlatform()->CallOnBackgroundThread(
            task, v8::Platform::kShortRunningTask);
      } else {
        main_task = task;
      }
      task = task->next_;
    }
    // Contribute on main thread.
    main_task->Run();
    delete main_task;
    // Wait for background tasks.
    for (size_t i = 0; i < num_tasks_; i++) {
      if (cancelable_task_manager_->TryAbort(task_ids[i]) !=
          CancelableTaskManager::kTaskAborted) {
        pending_tasks_->Wait();
      }
    }
    delete[] task_ids;
  }

 private:
  Item* items_;
  Task* tasks_;
  size_t num_items_;
  size_t num_tasks_;
  CancelableTaskManager* cancelable_task_manager_;
  base::Semaphore* pending_tasks_;
  DISALLOW_COPY_AND_ASSIGN(ItemParallelJob);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_ITEM_PARALLEL_JOB_
