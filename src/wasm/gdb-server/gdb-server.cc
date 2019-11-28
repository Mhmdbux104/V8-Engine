// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/gdb-server/gdb-server.h"

#include "src/utils/locked-queue-inl.h"
#include "src/wasm/gdb-server/gdb-server-thread.h"
#include "src/wasm/wasm-engine.h"

namespace v8 {
namespace internal {
namespace wasm {
namespace gdb_server {

static const uint32_t kMaxWasmCallStack = 20;

// A TaskRunner is an object that runs posted tasks (in the form of closure
// objects). Tasks are queued and run, in order, in the thread where the
// TaskRunner::RunMessageLoop() is called.
class TaskRunner {
 public:
  // Base class for a task object that can be posted to a TaskRunner.
  class Task {
   public:
    virtual ~Task() = default;

    // Executes the task in the TaskRunner thread.
    virtual void Run() = 0;
  };

  // Class SyncTask wraps a callback function that will be executed in the
  // TaskRunner thread.
  template <typename Callback>
  class SyncTask : public Task {
   public:
    SyncTask(base::Semaphore* ready_semaphore, Callback callback)
        : ready_semaphore_(ready_semaphore), callback_(callback) {}

   private:
    void Run() override {
      callback_();
      ready_semaphore_->Signal();
    }

    // A semaphore object passed by the thread that posts a task.
    // The sender can Wait on this semaphore to block until the task has
    // completed execution in the TaskRunner thread.
    base::Semaphore* ready_semaphore_;

    // The callback function to run.
    Callback callback_;
  };

  TaskRunner()
      : process_queue_semaphore_(0),
        nested_loop_count_(0),
        is_terminated_(false) {}

  // Starts the task runner. All tasks posted are run, in order, in the thread
  // that calls this function.
  void Run() {
    is_terminated_ = false;
    int loop_number = ++nested_loop_count_;
    while (nested_loop_count_ == loop_number && !is_terminated_) {
      std::shared_ptr<Task> task = GetNext();
      if (task) {
        task->Run();
      }
    }
  }

  // Terminates the task runner. Tasks that are still pending in the queue are
  // not discarded and will be executed when the task runner is restarted.
  void Terminate() {
    DCHECK_LT(0, nested_loop_count_);
    --nested_loop_count_;

    is_terminated_ = true;
    process_queue_semaphore_.Signal();
  }

  // Posts a task to the task runner, to be executed in the task runner thread.
  void Append(std::shared_ptr<Task> task) {
    queue_.Enqueue(std::move(task));
    process_queue_semaphore_.Signal();
  }

 private:
  std::shared_ptr<Task> GetNext() {
    while (!is_terminated_) {
      std::shared_ptr<Task> task;
      if (queue_.Dequeue(&task)) {
        return task;
      }
      process_queue_semaphore_.Wait();
    }
    return nullptr;
  }

  LockedQueue<std::shared_ptr<Task>> queue_;
  v8::base::Semaphore process_queue_semaphore_;
  int nested_loop_count_;
  std::atomic<bool> is_terminated_;

  DISALLOW_COPY_AND_ASSIGN(TaskRunner);
};

GdbServer::GdbServer() {
  DCHECK(FLAG_wasm_gdb_remote);

  task_runner_ = std::make_unique<TaskRunner>();

  // Spawns the GDB-stub thread where all the communication with the debugger
  // happens.
  thread_ = std::make_unique<GdbServerThread>(this);
  if (!thread_->StartAndInitialize()) {
    TRACE_GDB_REMOTE(
        "Cannot initialize thread, GDB-remote debugging will be disabled.\n");
    thread_ = nullptr;
  }
}

GdbServer::~GdbServer() {
  if (thread_) {
    // Waits for the GDB-stub thread to terminate.
    thread_->Stop();
    thread_->Join();
  }
}

void GdbServer::RunMessageLoopOnPause() { task_runner_->Run(); }

void GdbServer::QuitMessageLoopOnPause() { task_runner_->Terminate(); }

template <typename Callback>
void GdbServer::RunSyncTask(Callback callback) const {
  // Executed in the GDBServerThread.
  v8::base::Semaphore ready_semaphore(0);
  task_runner_->Append(std::make_shared<TaskRunner::SyncTask<Callback>>(
      &ready_semaphore, callback));
  ready_semaphore.Wait();
}

std::vector<GdbServer::WasmModuleInfo> GdbServer::GetLoadedModules() {
  // Executed in the GDBServerThread.
  std::vector<GdbServer::WasmModuleInfo> modules;

  RunSyncTask([this, &modules]() {
    // Executed in the isolate thread.
    base::LockGuard<base::RecursiveMutex> guard(&mutex_);

    for (const auto& pair : scripts_) {
      uint32_t module_id = pair.first;
      const WasmDebugScript* wasm_debug_script = pair.second.get();
      v8::Local<debug::WasmScript> wasm_script =
          wasm_debug_script->wasm_script_.Get(wasm_debug_script->isolate_);
      v8::Local<v8::String> name;
      std::string module_name;
      if (wasm_script->Name().ToLocal(&name)) {
        module_name =
            *(v8::String::Utf8Value(wasm_debug_script->isolate_, name));
      }
      modules.push_back({module_id, module_name});
    }
  });
  return modules;
}

bool GdbServer::GetWasmGlobal(uint32_t wasm_module_id, uint32_t index,
                              uint64_t* value) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([&result]() {
    // Executed in the isolate thread.
    // TODO(paolosev)
    result = false;
  });
  return result;
}

bool GdbServer::GetWasmLocal(uint32_t wasm_module_id, uint32_t frame_index,
                             uint32_t index, uint64_t* value) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([&result]() {
    // Executed in the isolate thread.
    // TODO(paolosev)
    result = false;
  });
  return result;
}

uint32_t GdbServer::GetWasmMemory(uint32_t module_id, uint32_t offset,
                                  uint8_t* buffer, uint32_t size) {
  // Executed in the GDBServerThread.
  uint32_t result = 0;
  RunSyncTask([&result]() {
    // Executed in the isolate thread.
    // TODO(paolosev)
    result = false;
  });
  return result;
}

uint32_t GdbServer::GetWasmModuleBytes(wasm_addr_t address, uint8_t* buffer,
                                       uint32_t size) {
  // Executed in the GDBServerThread.
  uint32_t result = 0;
  RunSyncTask([&result]() {
    // Executed in the isolate thread.
    // TODO(paolosev)
    result = false;
  });
  return result;
}

bool GdbServer::AddBreakpoint(uint32_t module_id, uint32_t offset) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([&result]() {
    // Executed in the isolate thread.
    // TODO(paolosev)
    result = false;
  });
  return result;
}

bool GdbServer::RemoveBreakpoint(uint32_t module_id, uint32_t offset) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([&result]() {
    // Executed in the isolate thread.
    // TODO(paolosev)
    result = false;
  });
  return result;
}

std::vector<wasm_addr_t> GdbServer::GetWasmCallStack() const {
  // Executed in the GDBServerThread.
  std::vector<wasm_addr_t> result;
  RunSyncTask([&result]() {
    // Executed in the isolate thread.
    // TODO(paolosev)
    result.clear();
  });
  return result;
}

void GdbServer::AddIsolate(Isolate* isolate) {
  // Executed in the isolate thread.
  base::LockGuard<base::RecursiveMutex> guard(&mutex_);

  if (isolate_delegates_.find(isolate) == isolate_delegates_.end()) {
    isolate_delegates_[isolate] =
        std::make_unique<DebugDelegate>(isolate, this);
  }
}

void GdbServer::RemoveIsolate(Isolate* isolate) {
  // Executed in the isolate thread.
  base::LockGuard<base::RecursiveMutex> guard(&mutex_);

  auto it = isolate_delegates_.find(isolate);
  if (it != isolate_delegates_.end()) {
    v8::Isolate* v8_isolate = reinterpret_cast<v8::Isolate*>(isolate);
    for (auto it = scripts_.begin(); it != scripts_.end();) {
      if (it->second->isolate_ == v8_isolate) {
        it = scripts_.erase(it);
      } else {
        ++it;
      }
    }
    isolate_delegates_.erase(it);
  }
}

void GdbServer::AddWasmModule(Local<debug::WasmScript> wasm_script) {
  base::LockGuard<base::RecursiveMutex> guard(&mutex_);
  v8::Isolate* isolate = wasm_script->GetIsolate();
  scripts_[wasm_script->Id()] =
      std::make_unique<WasmDebugScript>(WasmDebugScript(isolate, wasm_script));
}

GdbServer::DebugDelegate::DebugDelegate(Isolate* isolate, GdbServer* gdb_server)
    : isolate_(isolate), gdb_server_(gdb_server) {
  isolate_->SetCaptureStackTraceForUncaughtExceptions(
      true, kMaxWasmCallStack, v8::StackTrace::kOverview);

  // Register the delegate
  isolate_->debug()->SetDebugDelegate(this);
}

void GdbServer::DebugDelegate::ScriptCompiled(Local<debug::Script> script,
                                              bool is_live_edited,
                                              bool has_compile_error) {
  if (script->IsWasm()) {
    v8::Isolate* isolate = script->GetIsolate();
    DCHECK_EQ(reinterpret_cast<v8::Isolate*>(isolate_), isolate);
    gdb_server_->AddWasmModule(script.As<debug::WasmScript>());
  }
}

void GdbServer::DebugDelegate::BreakProgramRequested(
    Local<v8::Context> paused_context,
    const std::vector<debug::BreakpointId>& inspector_break_points_hit) {}

void GdbServer::DebugDelegate::ExceptionThrown(
    Local<v8::Context> paused_context, Local<Value> exception,
    Local<Value> promise, bool is_uncaught,
    debug::ExceptionType exception_type) {}

bool GdbServer::DebugDelegate::IsFunctionBlackboxed(
    Local<debug::Script> script, const debug::Location& start,
    const debug::Location& end) {
  return false;
}

GdbServer::WasmDebugScript::WasmDebugScript(
    v8::Isolate* isolate, Local<debug::WasmScript> wasm_script) {
  isolate_ = isolate;
  wasm_script_ = Global<debug::WasmScript>(isolate, wasm_script);
}

}  // namespace gdb_server
}  // namespace wasm
}  // namespace internal
}  // namespace v8
