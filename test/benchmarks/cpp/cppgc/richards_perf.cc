// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Rewrite of the JS version of the Richards benchmark that can be found at
//   https://github.com/chromium/octane/blob/master/richards.js
//
// The benchmark was originally implemented in BCPL by Martin Richards.

#include <cstdint>
#include <type_traits>

#include "include/cppgc/allocation.h"
#include "include/cppgc/garbage-collected.h"
#include "include/cppgc/member.h"
#include "include/cppgc/persistent.h"
#include "include/cppgc/visitor.h"
#include "src/base/macros.h"
#include "test/benchmarks/cpp/cppgc/utils.h"
#include "third_party/google_benchmark/src/include/benchmark/benchmark.h"

#if 0
#define TRACE_RICHARDS 1
#endif

using Richards = cppgc::internal::testing::BenchmarkWithHeap;

namespace {

enum class TaskType : uint8_t {
  kIdle,
  kWorker,
  kHandlerA,
  kHandlerB,
  kDeviceA,
  kDeviceB,

  kCount = kDeviceB + 1,
};

enum class TaskKind : uint8_t {
  kWork,
  kDevice,
};

class Packet final : public cppgc::GarbageCollected<Packet> {
 public:
  static constexpr size_t kDataSize = 4;

  Packet(Packet* list, TaskType id, TaskKind kind)
      : next_(list), id_(id), kind_(kind) {}

  TaskType id() const { return id_; }
  void set_id(TaskType id) { id_ = id; }
  TaskKind kind() const { return kind_; }

  int& a1() { return a1_; }
  int* a2() { return reinterpret_cast<int*>(a2_); }

  void set_next(Packet* next) { next_ = next; }
  Packet* next() const { return next_; }

  void Trace(cppgc::Visitor* visitor) const { visitor->Trace(next_); }

  Packet* AddTo(Packet* list);

 public:
  cppgc::Member<Packet> next_;
  TaskType id_;
  TaskKind kind_;
  int a1_ = 0;
  int a2_[kDataSize] = {0};
};

Packet* Packet::AddTo(Packet* list) {
  next_ = nullptr;
  if (!list) {
    return this;
  }
  Packet* current = list;
  while (current->next_) {
    current = current->next_;
  }
  current->next_ = this;
  return list;
}

enum class TaskState : int8_t {
  kRunning = 0,
  kRunnable = 1u << 0,
  kSuspended = 1u << 1,
  kHeld = 1u << 2,

  kSuspendedRunnable = kSuspended | kRunnable,
  kNotHeld = ~kHeld,
};

class Scheduler;

class TaskControlBlock : public cppgc::GarbageCollected<TaskControlBlock> {
 public:
  TaskControlBlock(Scheduler* scheduler, TaskType id, int priority,
                   Packet* packet);

  TaskControlBlock* Run();

  void set_next(TaskControlBlock* next) { next_ = next; }
  TaskControlBlock* next() const { return next_; }
  TaskType id() const { return id_; }
  int priority() const { return priority_; }

  virtual void Trace(cppgc::Visitor* visitor) const {
    visitor->Trace(next_);
    visitor->Trace(work_queue_);
  }

  void SetRunning() { state_ = TaskState::kRunning; }
  void MarkAsNotHeld() {
    state_ = static_cast<TaskState>(static_cast<int8_t>(state_) &
                                    static_cast<int8_t>(TaskState::kNotHeld));
  }
  void MarkAsHeld() {
    state_ = static_cast<TaskState>(static_cast<int8_t>(state_) |
                                    static_cast<int8_t>(TaskState::kHeld));
  }
  bool IsHeldOrSuspended() const {
    return ((static_cast<int8_t>(state_) &
             static_cast<int8_t>(TaskState::kHeld)) != 0) ||
           (state_ == TaskState::kSuspended);
  }
  void MarkAsSuspended() {
    state_ = static_cast<TaskState>(static_cast<int8_t>(state_) |
                                    static_cast<int8_t>(TaskState::kSuspended));
  }
  void MarkAsRunnable() {
    state_ = static_cast<TaskState>(static_cast<int8_t>(state_) |
                                    static_cast<int8_t>(TaskState::kRunnable));
  }

  TaskControlBlock* CheckTcbAdd(TaskControlBlock* tcb, Packet* packet);

 protected:
  virtual TaskControlBlock* RunInternal(Packet*) = 0;
  virtual const char* ToString() = 0;
  Scheduler* scheduler() const { return scheduler_; }

  const cppgc::Member<Scheduler> scheduler_;
  cppgc::Member<TaskControlBlock> next_;
  TaskType id_;
  int priority_;
  cppgc::Member<Packet> work_queue_;
  TaskState state_;
};

TaskControlBlock::TaskControlBlock(Scheduler* scheduler, TaskType id,
                                   int priority, Packet* packet)
    : scheduler_(scheduler),
      id_(id),
      priority_(priority),
      work_queue_(packet),
      state_(packet ? TaskState::kSuspendedRunnable : TaskState::kSuspended) {}

TaskControlBlock* TaskControlBlock::Run() {
#ifdef TRACE_RICHARDS
  fprintf(stderr, "tcb { %s @ %zu }\n", ToString(),
          static_cast<size_t>(state_));
#endif  // TRACE_RICHARDS
  Packet* packet;
  if (state_ == TaskState::kSuspendedRunnable) {
    packet = work_queue_;
    work_queue_ = work_queue_->next_;
    state_ = work_queue_ ? TaskState::kRunnable : TaskState::kRunning;
  } else {
    packet = nullptr;
  }
  return RunInternal(packet);
}

TaskControlBlock* TaskControlBlock::CheckTcbAdd(TaskControlBlock* tcb,
                                                Packet* packet) {
  if (!work_queue_) {
    work_queue_ = packet;
    MarkAsRunnable();
    if (priority_ > tcb->priority()) {
      return this;
    }
  } else {
    work_queue_ = packet->AddTo(work_queue_);
  }

  return tcb;
}

class Scheduler final : public cppgc::GarbageCollected<Scheduler> {
 public:
  Scheduler() = default;

  void Trace(cppgc::Visitor* visitor) const {
    visitor->Trace(task_list_);
    for (size_t i = 0u; i < kTaskCount; i++) {
      visitor->Trace(blocks_[i]);
    }
  }

  void AddTask(TaskControlBlock* task);

  void Schedule();

  TaskControlBlock* HoldCurrent();
  TaskControlBlock* SuspendCurrent();
  TaskControlBlock* Release(TaskType);
  TaskControlBlock* Queue(Packet*);

  void MarkCurrentTcbAsRunning() { current_tcb_->SetRunning(); }

  size_t hold_count() const { return hold_count_; }
  size_t queue_count() const { return queue_count_; }

 private:
  static constexpr size_t kTaskCount =
      static_cast<std::underlying_type_t<TaskType>>(TaskType::kCount);

  cppgc::Member<TaskControlBlock> current_tcb_;
  cppgc::Member<TaskControlBlock> task_list_;
  cppgc::Member<TaskControlBlock> blocks_[kTaskCount];
  TaskType current_id_;
  size_t hold_count_ = 0;
  size_t queue_count_ = 0;
};

void Scheduler::AddTask(TaskControlBlock* task) {
  current_tcb_ = task;
  current_tcb_->set_next(task_list_);
  task_list_ = current_tcb_;
  blocks_[static_cast<uint8_t>(task->id())] = current_tcb_;
}

void Scheduler::Schedule() {
  current_tcb_ = task_list_;
  while (current_tcb_) {
    if (current_tcb_->IsHeldOrSuspended()) {
      current_tcb_ = current_tcb_->next();
    } else {
      current_id_ = current_tcb_->id();
      current_tcb_ = current_tcb_->Run();
    }
  }
}

TaskControlBlock* Scheduler::Release(TaskType task) {
  TaskControlBlock* tcb = blocks_[static_cast<uint8_t>(task)];
  if (!tcb) return tcb;

  tcb->MarkAsNotHeld();
  if (tcb->priority() > current_tcb_->priority()) {
    return tcb;
  }
  return current_tcb_;
}

TaskControlBlock* Scheduler::Queue(Packet* packet) {
  TaskControlBlock* tcb = blocks_[static_cast<uint8_t>(packet->id())];
  if (!tcb) return tcb;

  queue_count_++;
  packet->set_next(nullptr);
  packet->set_id(current_id_);

  return tcb->CheckTcbAdd(current_tcb_, packet);
}

TaskControlBlock* Scheduler::HoldCurrent() {
  hold_count_++;
  current_tcb_->MarkAsHeld();
  return current_tcb_->next();
}

TaskControlBlock* Scheduler::SuspendCurrent() {
  current_tcb_->MarkAsSuspended();
  return current_tcb_;
}

class IdleTask final : public TaskControlBlock {
 public:
  IdleTask(Scheduler* scheduler, int v1, size_t count);

 protected:
  TaskControlBlock* RunInternal(Packet*) final;
  const char* ToString() final { return "IdleTask"; }

 private:
  int v1_;
  size_t count_;
};

IdleTask::IdleTask(Scheduler* scheduler, int v1, size_t count)
    : TaskControlBlock(scheduler, TaskType::kIdle, 0, nullptr),
      v1_(v1),
      count_(count) {}

TaskControlBlock* IdleTask::RunInternal(Packet*) {
  if (--count_ == 0) {
    return scheduler()->HoldCurrent();
  }

  if ((v1_ & 1) == 0) {
    v1_ = (v1_ >> 1);
    return scheduler()->Release(TaskType::kDeviceA);
  } else {
    v1_ = (v1_ >> 1) ^ 0xD008;
    return scheduler()->Release(TaskType::kDeviceB);
  }
}

class WorkerTask final : public TaskControlBlock {
 public:
  WorkerTask(Scheduler* scheduler, TaskType id, int priority, Packet* queue,
             TaskType v1);

 protected:
  TaskControlBlock* RunInternal(Packet*) final;
  const char* ToString() final { return "WorkerTask"; }

 private:
  TaskType v1_;
  int v2_ = 0;
};

WorkerTask::WorkerTask(Scheduler* scheduler, TaskType id, int priority,
                       Packet* queue, TaskType v1)
    : TaskControlBlock(scheduler, id, priority, queue), v1_(v1) {}

TaskControlBlock* WorkerTask::RunInternal(Packet* packet) {
  if (!packet) return scheduler()->SuspendCurrent();

  if (v1_ == TaskType::kHandlerA) {
    v1_ = TaskType::kHandlerB;
  } else {
    v1_ = TaskType::kHandlerA;
  }
  packet->set_id(v1_);
  packet->a1() = 0;
  for (size_t i = 0; i < Packet::kDataSize; i++) {
    v2_++;
    if (v2_ > 26) v2_ = 1;
    packet->a2()[i] = v2_;
  }
  return scheduler()->Queue(packet);
}

class HandlerTask final : public TaskControlBlock {
 public:
  HandlerTask(Scheduler* scheduler, TaskType id, int priority, Packet* queue);

 protected:
  TaskControlBlock* RunInternal(Packet*) final;
  const char* ToString() final { return "HandlerTask"; }

 private:
  cppgc::Member<Packet> v1_;
  cppgc::Member<Packet> v2_;
};

HandlerTask::HandlerTask(Scheduler* scheduler, TaskType id, int priority,
                         Packet* queue)
    : TaskControlBlock(scheduler, id, priority, queue) {}

TaskControlBlock* HandlerTask::RunInternal(Packet* packet) {
  if (packet) {
    if (packet->kind() == TaskKind::kWork) {
      v1_ = packet->AddTo(v1_);
    } else {
      v2_ = packet->AddTo(v2_);
    }
  }
  if (v1_) {
    int count = v1_->a1();
    if (static_cast<unsigned>(count) < Packet::kDataSize) {
      if (v2_) {
        Packet* tmp = v2_;
        v2_ = v2_->next();
        tmp->a1() = v1_->a2()[count];
        v1_->a1() = count + 1;
        return scheduler()->Queue(tmp);
      }
    } else {
      Packet* tmp = v1_;
      v1_ = v1_->next();
      return scheduler()->Queue(tmp);
    }
  }
  return scheduler()->SuspendCurrent();
}

class DeviceTask final : public TaskControlBlock {
 public:
  DeviceTask(Scheduler* scheduler, TaskType id, int priority);

 protected:
  TaskControlBlock* RunInternal(Packet*) final;
  const char* ToString() final { return "DeviceTask"; }

 private:
  cppgc::Member<Packet> v1_;
};

DeviceTask::DeviceTask(Scheduler* scheduler, TaskType id, int priority)
    : TaskControlBlock(scheduler, id, priority, nullptr) {}

TaskControlBlock* DeviceTask::RunInternal(Packet* packet) {
  if (!packet) {
    if (!v1_) {
      return scheduler()->SuspendCurrent();
    }
    Packet* tmp = v1_;
    v1_ = nullptr;
    return scheduler()->Queue(tmp);
  }
  v1_ = packet;
  return scheduler()->HoldCurrent();
}

bool RunRichards(cppgc::Heap& heap) {
  auto* scheduler =
      cppgc::MakeGarbageCollected<Scheduler>(heap.GetAllocationHandle());

  scheduler->AddTask(cppgc::MakeGarbageCollected<IdleTask>(
      heap.GetAllocationHandle(), scheduler, 1, 1000));
  scheduler->MarkCurrentTcbAsRunning();

  Packet* queue;

  queue = cppgc::MakeGarbageCollected<Packet>(
      heap.GetAllocationHandle(), nullptr, TaskType::kWorker, TaskKind::kWork);
  queue = cppgc::MakeGarbageCollected<Packet>(
      heap.GetAllocationHandle(), queue, TaskType::kWorker, TaskKind::kWork);
  scheduler->AddTask(cppgc::MakeGarbageCollected<WorkerTask>(
      heap.GetAllocationHandle(), scheduler, TaskType::kWorker, 1000, queue,
      TaskType::kHandlerA));

  queue = cppgc::MakeGarbageCollected<Packet>(heap.GetAllocationHandle(),
                                              nullptr, TaskType::kDeviceA,
                                              TaskKind::kDevice);
  queue = cppgc::MakeGarbageCollected<Packet>(
      heap.GetAllocationHandle(), queue, TaskType::kDeviceA, TaskKind::kDevice);
  queue = cppgc::MakeGarbageCollected<Packet>(
      heap.GetAllocationHandle(), queue, TaskType::kDeviceA, TaskKind::kDevice);
  scheduler->AddTask(cppgc::MakeGarbageCollected<HandlerTask>(
      heap.GetAllocationHandle(), scheduler, TaskType::kHandlerA, 2000, queue));

  queue = cppgc::MakeGarbageCollected<Packet>(heap.GetAllocationHandle(),
                                              nullptr, TaskType::kDeviceB,
                                              TaskKind::kDevice);
  queue = cppgc::MakeGarbageCollected<Packet>(
      heap.GetAllocationHandle(), queue, TaskType::kDeviceB, TaskKind::kDevice);
  queue = cppgc::MakeGarbageCollected<Packet>(
      heap.GetAllocationHandle(), queue, TaskType::kDeviceB, TaskKind::kDevice);
  scheduler->AddTask(cppgc::MakeGarbageCollected<HandlerTask>(
      heap.GetAllocationHandle(), scheduler, TaskType::kHandlerB, 3000, queue));

  scheduler->AddTask(cppgc::MakeGarbageCollected<DeviceTask>(
      heap.GetAllocationHandle(), scheduler, TaskType::kDeviceA, 4000));

  scheduler->AddTask(cppgc::MakeGarbageCollected<DeviceTask>(
      heap.GetAllocationHandle(), scheduler, TaskType::kDeviceB, 5000));

  scheduler->Schedule();

  constexpr size_t kExpectedQueueCount = 2322;
  constexpr size_t kExpectedHoldCunt = 928;
  if (kExpectedQueueCount != scheduler->queue_count() ||
      kExpectedHoldCunt != scheduler->hold_count()) {
    fprintf(stderr,
            "Richards: inconsistent results: queue count: %zu (expected: %zu), "
            "hold "
            "count: %zu (expected %zu).\n",
            scheduler->queue_count(), kExpectedQueueCount,
            scheduler->hold_count(), kExpectedHoldCunt);
    return false;
  }
  return true;
}

}  // namespace

BENCHMARK_F(Richards, V1)(benchmark::State& st) {
  for (auto _ : st) {
    USE(_);
    const bool valid_result = RunRichards(heap());
    if (!valid_result) {
      st.SkipWithError("Aborting benchmarking to to inconsistent results.");
    }
  }
}
