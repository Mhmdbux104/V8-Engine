// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/gdb-server/gdb-server.h"

#include <inttypes.h>
#include "src/api/api-inl.h"
#include "src/api/api.h"
#include "src/execution/frames.h"
#include "src/utils/locked-queue-inl.h"
#include "src/wasm/gdb-server/gdb-server-thread.h"
#include "src/wasm/wasm-engine.h"
#include "src/wasm/wasm-objects.h"
#include "src/wasm/wasm-value.h"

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

// Convert a WasmValue into a 64 bit unsigned number.
// TODO(paolosev): Supports all possible types.
bool WasmValueToUint64(const wasm::WasmValue& wasm_value, uint64_t* value) {
  switch (wasm_value.type()) {
    case wasm::kWasmI32:
      *value = wasm_value.to_i32();
      return true;
    case wasm::kWasmI64:
      *value = wasm_value.to_i64();
      return true;
    case wasm::kWasmF32:  // TODO(paolosev)
      *value = wasm_value.to_f32();
      return true;
    case wasm::kWasmF64:  // TODO(paolosev)
      *value = wasm_value.to_f64();
      return true;
    case wasm::kWasmS128:
    case wasm::kWasmAnyRef:
    default:
      // Not supported    // TODO(paolosev)
      return false;
  }
}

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

v8::Local<debug::WasmScript> GdbServer::GetWasmScript(uint32_t module_id) {
  base::LockGuard<base::RecursiveMutex> guard(&mutex_);

  ScriptsMap::const_iterator scriptIterator = scripts_.find(module_id);
  if (scriptIterator != scripts_.end()) {
    const WasmDebugScript* wasm_debug_script = scriptIterator->second.get();
    return wasm_debug_script->wasm_script_.Get(wasm_debug_script->isolate_);
  }
  return v8::Local<debug::WasmScript>();
}

Handle<WasmInstanceObject> GdbServer::GetWasmInstance(uint32_t module_id) {
  v8::Local<debug::WasmScript> wasm_script = GetWasmScript(module_id);
  if (!wasm_script.IsEmpty()) {
    Handle<Script> script = Utils::OpenHandle(*wasm_script);
    DCHECK_EQ(Script::TYPE_WASM, script->type());
    Isolate* isolate = script->GetIsolate();

    // Only uses the first instance of this module.
    Handle<WeakArrayList> weak_instance_list(script->wasm_weak_instance_list(),
                                             isolate);
    if (weak_instance_list->length() > 0) {
      MaybeObject maybe_instance = weak_instance_list->Get(0);
      if (maybe_instance->IsWeak()) {
        Handle<WasmInstanceObject> instance(
            WasmInstanceObject::cast(maybe_instance->GetHeapObjectAssumeWeak()),
            isolate);
        return instance;
      }
    }
  }
  return Handle<WasmInstanceObject>::null();
}

bool GdbServer::GetWasmGlobal(uint32_t wasm_module_id, uint32_t index,
                              uint64_t* value) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([this, &result, wasm_module_id, index, value]() {
    // Executed in the isolate thread.

    DisallowHeapAllocation no_gc;
    Handle<WasmInstanceObject> instance = GetWasmInstance(wasm_module_id);
    if (!instance.is_null()) {
      i::Isolate* isolate =
          reinterpret_cast<i::Isolate*>(instance->GetIsolate());
      Handle<WasmModuleObject> module_object(instance->module_object(),
                                             isolate);
      const wasm::WasmModule* module = module_object->module();
      if (index < module->globals.size()) {
        wasm::WasmValue wasm_value = WasmInstanceObject::GetGlobalValue(
            instance, module->globals[index]);
        result = WasmValueToUint64(wasm_value, value);
      }
    }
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

uint32_t GdbServer::GetWasmMemory(uint32_t wasm_module_id, uint32_t offset,
                                  uint8_t* buffer, uint32_t size) {
  // Executed in the GDBServerThread.
  uint32_t bytes_read = 0;
  RunSyncTask([this, &bytes_read, wasm_module_id, offset, buffer, size]() {
    // Executed in the isolate thread.

    DisallowHeapAllocation no_gc;
    Handle<WasmInstanceObject> instance = GetWasmInstance(wasm_module_id);
    if (!instance.is_null()) {
      uint8_t* mem_start = instance->memory_start();
      size_t mem_size = instance->memory_size();
      if (static_cast<uint64_t>(offset) + size <= mem_size) {
        memcpy(buffer, mem_start + offset, size);
        bytes_read = size;
      } else if (offset < mem_size) {
        bytes_read = static_cast<uint32_t>(mem_size) - offset;
        memcpy(buffer, mem_start + offset, bytes_read);
      }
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

    DisallowHeapAllocation no_gc;
    Handle<WasmInstanceObject> instance = GetWasmInstance(wasm_addr.ModuleId());
    if (!instance.is_null()) {
      i::Isolate* isolate =
          reinterpret_cast<i::Isolate*>(instance->GetIsolate());
      Handle<WasmModuleObject> module_object(instance->module_object(),
                                             isolate);
      wasm::NativeModule* native_module = module_object->native_module();
      const wasm::ModuleWireBytes wire_bytes(native_module->wire_bytes());
      uint32_t offset = wasm_addr.Offset();
      if (offset < wire_bytes.length()) {
        uint32_t module_size = static_cast<uint32_t>(wire_bytes.length());
        bytes_read = module_size - offset >= size ? size : module_size - offset;
        memcpy(buffer, wire_bytes.start() + offset, bytes_read);
      }
    }
  });
  return bytes_read;
}

bool GdbServer::AddBreakpoint(uint32_t module_id, uint32_t offset) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([this, &result, module_id, offset]() {
    // Executed in the isolate thread.

    v8::Local<debug::WasmScript> wasm_script = GetWasmScript(module_id);
    if (!wasm_script.IsEmpty()) {
      Handle<Script> script = Utils::OpenHandle(*wasm_script);
      Isolate* isolate = script->GetIsolate();
      Handle<String> condition = isolate->factory()->empty_string();
      int breakpoint_id = 0;
      int breakpoint_address = static_cast<int>(offset);
      if (isolate->debug()->SetBreakPointForScript(
              script, condition, &breakpoint_address, &breakpoint_id)) {
        breakpoints_[wasm_addr_t(module_id, offset)] = breakpoint_id;
        result = true;
      }
    }
  });
  return result;
}

bool GdbServer::RemoveBreakpoint(uint32_t module_id, uint32_t offset) {
  // Executed in the GDBServerThread.
  bool result = false;
  RunSyncTask([this, &result, module_id, offset]() {
    // Executed in the isolate thread.

    BreakpointsMap::iterator it =
        breakpoints_.find(wasm_addr_t(module_id, offset));
    if (it != breakpoints_.end()) {
      int breakpoint_id = it->second;
      breakpoints_.erase(it);
      v8::Local<debug::WasmScript> wasm_script = GetWasmScript(module_id);
      if (!wasm_script.IsEmpty()) {
        i::Handle<i::Script> script = Utils::OpenHandle(*wasm_script);
        i::Isolate* isolate = script->GetIsolate();
        Handle<BreakPoint> breakpoint = isolate->factory()->NewBreakPoint(
            breakpoint_id, isolate->factory()->empty_string());
        result = WasmScript::ClearBreakPoint(script, static_cast<int>(offset),
                                             breakpoint);
      }
    }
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
  // Executed in the isolate thread.
  base::LockGuard<base::RecursiveMutex> guard(&mutex_);

  DCHECK_EQ(Script::TYPE_WASM, Utils::OpenHandle(*wasm_script)->type());
  v8::Isolate* isolate = wasm_script->GetIsolate();
  scripts_[wasm_script->Id()] =
      std::make_unique<WasmDebugScript>(WasmDebugScript(isolate, wasm_script));
}

Target& GdbServer::GetTarget() { return thread_->GetTarget(); }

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
    // For the moment we skip all not-Wasm stack frames.
    // TODO(paolosev): Display intermediate JS frames with no symbols.
    if (stack_frame->IsWasm()) {
      uint32_t module_id = stack_frame->GetScriptId();
      // Column is 1-based.
      uint32_t offset = stack_frame->GetColumn() - 1;
      call_stack.push_back({module_id, offset});
    }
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

GdbServer::WasmDebugScript::WasmDebugScript(
    v8::Isolate* isolate, Local<debug::WasmScript> wasm_script) {
  isolate_ = isolate;
  wasm_script_ = Global<debug::WasmScript>(isolate, wasm_script);
}

}  // namespace gdb_server
}  // namespace wasm
}  // namespace internal
}  // namespace v8
