// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/gdb-server/gdb-server.h"

#include <inttypes.h>
#include "src/api/api-inl.h"
#include "src/api/api.h"
#include "src/utils/locked-queue-inl.h"
#include "src/wasm/gdb-server/gdb-server-thread.h"
#include "src/wasm/wasm-interpreter.h"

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

GdbServer::GdbServer() { task_runner_ = std::make_unique<TaskRunner>(); }

// static
std::unique_ptr<GdbServer> GdbServer::Create() {
  DCHECK(FLAG_wasm_gdb_remote);

  std::unique_ptr<GdbServer> gdb_server(new GdbServer());

  // Spawns the GDB-stub thread where all the communication with the debugger
  // happens.
  gdb_server->thread_ = std::make_unique<GdbServerThread>(gdb_server.get());
  if (!gdb_server->thread_->StartAndInitialize()) {
    TRACE_GDB_REMOTE(
        "Cannot initialize thread, GDB-remote debugging will be disabled.\n");
    return nullptr;
  }
  return gdb_server;
}

GdbServer::~GdbServer() {
  // All Isolates have been deregistered.
  DCHECK(isolate_delegates_.empty());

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
    for (const auto& pair : scripts_) {
      uint32_t module_id = pair.first;
      const WasmModuleDebug* module_debug = pair.second.get();
      modules.push_back({module_id, module_debug->GetModuleName()});
    }
  });
  return modules;
}

WasmModuleDebug* GdbServer::GetModuleDebugHandler(uint32_t module_id) {
  // Always executed in the isolate thread.
  ScriptsMap::const_iterator scriptIterator = scripts_.find(module_id);
  if (scriptIterator != scripts_.end()) {
    return scriptIterator->second.get();
  }
  return nullptr;
}

bool GdbServer::GetWasmGlobal(uint32_t wasm_module_id, uint32_t frame_index,
                              uint32_t index, uint64_t* value) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([this, &result, wasm_module_id, frame_index, index, value]() {
    // Executed in the isolate thread.
    WasmModuleDebug* module_debug = GetModuleDebugHandler(wasm_module_id);
    if (module_debug) {
      result = module_debug->GetWasmGlobal(frame_index, index, value);
    }
  });
  return result;
}

bool GdbServer::GetWasmLocal(uint32_t wasm_module_id, uint32_t frame_index,
                             uint32_t index, uint64_t* value) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([this, &result, wasm_module_id, frame_index, index, value]() {
    // Executed in the isolate thread.
    WasmModuleDebug* module_debug = GetModuleDebugHandler(wasm_module_id);
    if (module_debug) {
      result = module_debug->GetWasmLocal(frame_index, index, value);
    }
  });
  return result;
}

uint32_t GdbServer::GetWasmMemory(uint32_t wasm_module_id, uint32_t frame_index,
                                  uint32_t offset, uint8_t* buffer,
                                  uint32_t size) {
  // Executed in the GDBServerThread.
  uint32_t bytes_read = 0;
  RunSyncTask(
      [this, &bytes_read, wasm_module_id, frame_index, offset, buffer, size]() {
        // Executed in the isolate thread.
        WasmModuleDebug* module_debug = GetModuleDebugHandler(wasm_module_id);
        if (module_debug) {
          bytes_read =
              module_debug->GetWasmMemory(frame_index, offset, buffer, size);
        }
      });
  return bytes_read;
}

uint32_t GdbServer::GetWasmModuleBytes(wasm_addr_t wasm_addr, uint8_t* buffer,
                                       uint32_t size) {
  // Executed in the GDBServerThread.
  uint32_t bytes_read = 0;
  RunSyncTask([this, &bytes_read, wasm_addr, buffer, size]() {
    // Executed in the isolate thread.
    WasmModuleDebug* module_debug = GetModuleDebugHandler(wasm_addr.ModuleId());
    if (module_debug) {
      bytes_read = module_debug->GetWasmModuleBytes(wasm_addr, buffer, size);
    }
  });
  return bytes_read;
}

bool GdbServer::AddBreakpoint(uint32_t wasm_module_id, uint32_t offset) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([this, &result, wasm_module_id, offset]() {
    // Executed in the isolate thread.
    WasmModuleDebug* module_debug = GetModuleDebugHandler(wasm_module_id);
    if (module_debug) {
      int breakpoint_id = 0;
      if (module_debug->AddBreakpoint(offset, &breakpoint_id)) {
        breakpoints_[wasm_addr_t(wasm_module_id, offset)] = breakpoint_id;
        result = true;
      }
    }
  });
  return result;
}

bool GdbServer::RemoveBreakpoint(uint32_t wasm_module_id, uint32_t offset) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([this, &result, wasm_module_id, offset]() {
    // Executed in the isolate thread.
    BreakpointsMap::iterator it =
        breakpoints_.find(wasm_addr_t(wasm_module_id, offset));
    if (it != breakpoints_.end()) {
      int breakpoint_id = it->second;
      breakpoints_.erase(it);

      WasmModuleDebug* module_debug = GetModuleDebugHandler(wasm_module_id);
      if (module_debug) {
        result = module_debug->RemoveBreakpoint(offset, breakpoint_id);
      }
    }
  });
  return result;
}

std::vector<wasm_addr_t> GdbServer::GetWasmCallStack() const {
  // Executed in the GDBServerThread.
  std::vector<wasm_addr_t> result;
  RunSyncTask([this, &result]() {
    // Executed in the isolate thread.
    result = GetTarget().GetCallStack();
  });
  return result;
}

void GdbServer::AddIsolate(Isolate* isolate) {
  // Executed in the isolate thread.
  if (isolate_delegates_.find(isolate) == isolate_delegates_.end()) {
    isolate_delegates_[isolate] =
        std::make_unique<DebugDelegate>(isolate, this);
  }
}

void GdbServer::RemoveIsolate(Isolate* isolate) {
  // Executed in the isolate thread.
  auto it = isolate_delegates_.find(isolate);
  if (it != isolate_delegates_.end()) {
    for (auto it = scripts_.begin(); it != scripts_.end();) {
      if (it->second->GetIsolate() == isolate) {
        it = scripts_.erase(it);
      } else {
        ++it;
      }
    }
    isolate_delegates_.erase(it);
  }
}

void GdbServer::Suspend() {
  // Executed in the GDBServerThread.
  WasmInterpreter::Suspend();
}

void GdbServer::PrepareStep() {
  // Executed in the GDBServerThread.
  wasm_addr_t pc = GetTarget().GetCurrentPc();
  RunSyncTask([this, pc]() {
    // Executed in the isolate thread.
    WasmModuleDebug* module_debug = GetModuleDebugHandler(pc.ModuleId());
    if (module_debug) {
      module_debug->PrepareStep();
    }
  });
}

void GdbServer::AddWasmModule(Local<debug::WasmScript> wasm_script) {
  // Executed in the isolate thread.
  DCHECK_EQ(Script::TYPE_WASM, Utils::OpenHandle(*wasm_script)->type());
  v8::Isolate* isolate = wasm_script->GetIsolate();
  scripts_[wasm_script->Id()] =
      std::make_unique<WasmModuleDebug>(WasmModuleDebug(isolate, wasm_script));
}

Target& GdbServer::GetTarget() const { return thread_->GetTarget(); }

GdbServer::DebugDelegate::DebugDelegate(Isolate* isolate, GdbServer* gdb_server)
    : isolate_(isolate), gdb_server_(gdb_server) {
  isolate_->SetCaptureStackTraceForUncaughtExceptions(
      true, kMaxWasmCallStack, v8::StackTrace::kOverview);

  // Register the delegate
  isolate_->debug()->SetDebugDelegate(this);
}

GdbServer::DebugDelegate::~DebugDelegate() {
  // Deregister the delegate
  isolate_->debug()->SetDebugDelegate(nullptr);
}

void GdbServer::DebugDelegate::ScriptCompiled(Local<debug::Script> script,
                                              bool is_live_edited,
                                              bool has_compile_error) {
  // Executed in the isolate thread.
  if (script->IsWasm()) {
    v8::Isolate* isolate = script->GetIsolate();
    DCHECK_EQ(reinterpret_cast<v8::Isolate*>(isolate_), isolate);
    gdb_server_->AddWasmModule(script.As<debug::WasmScript>());
  }
}

std::vector<wasm_addr_t> GdbServer::DebugDelegate::CalculateCallStack(
    v8::Local<v8::StackTrace> stack_trace) const {
  std::vector<wasm_addr_t> call_stack;
  for (int i = 0; i < stack_trace->GetFrameCount(); i++) {
    v8::Local<v8::StackFrame> stack_frame =
        stack_trace->GetFrame(reinterpret_cast<v8::Isolate*>(isolate_), i);

    uint32_t module_id = stack_frame->GetScriptId();
    // Column is 1-based.
    uint32_t offset = stack_frame->GetColumn() - 1;
    call_stack.push_back({module_id, offset});
  }
  return call_stack;
}

void GdbServer::DebugDelegate::BreakProgramRequested(
    // Executed in the isolate thread.
    Local<v8::Context> paused_context,
    const std::vector<debug::BreakpointId>& inspector_break_points_hit) {
  Handle<FixedArray> stack_trace = isolate_->CaptureCurrentStackTrace(
      kMaxWasmCallStack, v8::StackTrace::kOverview);
  std::vector<wasm_addr_t> call_stack =
      CalculateCallStack(Utils::StackTraceToLocal(stack_trace));
  gdb_server_->GetTarget().OnProgramBreak(call_stack);
  gdb_server_->RunMessageLoopOnPause();
}

void GdbServer::DebugDelegate::ExceptionThrown(
    // Executed in the isolate thread.
    Local<v8::Context> paused_context, Local<Value> exception,
    Local<Value> promise, bool is_uncaught,
    debug::ExceptionType exception_type) {
  if (exception_type == v8::debug::kException && is_uncaught) {
    v8::Local<v8::StackTrace> stack_trace =
        debug::GetDetailedStackTrace(reinterpret_cast<v8::Isolate*>(isolate_),
                                     v8::Local<v8::Object>::Cast(exception));
    std::vector<wasm_addr_t> call_stack = CalculateCallStack(stack_trace);
    gdb_server_->GetTarget().OnException(call_stack);
    gdb_server_->RunMessageLoopOnPause();
  }
}

bool GdbServer::DebugDelegate::IsFunctionBlackboxed(
    // Executed in the isolate thread.
    Local<debug::Script> script, const debug::Location& start,
    const debug::Location& end) {
  return false;
}

}  // namespace gdb_server
}  // namespace wasm
}  // namespace internal
}  // namespace v8
