// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_PROFILER_INTERPRETED_FUNCTIONS_REGISTRY_H_
#define V8_PROFILER_INTERPRETED_FUNCTIONS_REGISTRY_H_

#include "src/logging/code-events.h"
#include "src/profiler/weak-code-registry.h"

namespace v8 {
namespace internal {

// This class is useful to avoid a possible deadlock that can happen when the V8
// internal profiler runs (for example started by the DevTools Profiler tool)
// while an ETW tracing session is active and the
// --interpreted-frames-native-stack is set. The profiled thread gets suspended
// before taking a sample (see Sampler::DoSample) and then
// StackFrameIteratorForProfiler traverses the V8 stack frames.
//
// The deadlock could happen because, in order to check whether a stack frame
// belonged to an InterpreterEntryTrampolineForProfiling (one of the copies of
// the InterpreterEntryTrampoline builtins that are generated to identify the JS
// function being interpreted), we called:
//
//   Heap::FindCodeForInnerPointer(pc);
//
// and this code can acquire several mutexes (See IsInterpreterFramePc() in
// execution/frames.cc):
//
// 1) first CodeLargeObjectSpace::FindPage() is called to find the page that
// correspond to an instruction address, so acquiring
// LargeObjectSpace::allocation_mutex_,
//
// 2) then CodeObjectRegistry::GetCodeObjectStartFromInnerAddress() is called in
// the registry allocated for that page, to find the Code object for that
// address, so acquiring CodeObjectRegistry::code_object_registry_mutex_.
//
// But if the profiled thread happened to be suspended just while it had
// acquired one of the same mutexes, for example because a new Code object was
// being added to a CodeObjectRegistry, then the sampler thread would block in
// one of these mutexes and the profiled thread would never resume.
//
// In order to avoid the possible deadlock, we store here in a map the code
// ranges of all InterpreterEntryTrampolineForProfiling code objects and we use
// it to avoid calls to Heap::FindCodeForInnerPointer() and we make sure to
// acquire this map's mutex before suspending the profiled thread, so before
// calling Sampler::DoSample().
//
class V8_EXPORT_PRIVATE InterpretedFunctionsRegistry
    : public LogEventListener,
      public WeakCodeRegistry::Listener {
 public:
  explicit InterpretedFunctionsRegistry(Isolate* isolate)
      : isolate_(isolate), weak_code_registry_(isolate) {}

  // LogEventListener
  void CodeCreateEvent(CodeTag tag, Handle<AbstractCode> code,
                       const char* name) final {}
  void CodeCreateEvent(CodeTag tag, Handle<AbstractCode> code,
                       Handle<Name> name) final {}
  void CodeCreateEvent(CodeTag tag, Handle<AbstractCode> code,
                       Handle<SharedFunctionInfo> shared,
                       Handle<Name> script_name) final {}
  void CodeCreateEvent(CodeTag tag, Handle<AbstractCode> code,
                       Handle<SharedFunctionInfo> shared,
                       Handle<Name> script_name, int line, int column) final;
#if V8_ENABLE_WEBASSEMBLY
  void CodeCreateEvent(CodeTag tag, const wasm::WasmCode* code,
                       wasm::WasmName name, const char* source_url,
                       int code_offset, int script_id) final {}
#endif  // V8_ENABLE_WEBASSEMBLY
  void CallbackEvent(Handle<Name> name, Address entry_point) final {}
  void GetterCallbackEvent(Handle<Name> name, Address entry_point) final {}
  void SetterCallbackEvent(Handle<Name> name, Address entry_point) final {}
  void RegExpCodeCreateEvent(Handle<AbstractCode> code,
                             Handle<String> source) final {}
  void CodeMoveEvent(InstructionStream from, InstructionStream to) final;
  void BytecodeMoveEvent(BytecodeArray from, BytecodeArray to) final {}
  void SharedFunctionInfoMoveEvent(Address from, Address to) final {}
  void NativeContextMoveEvent(Address from, Address to) final {}
  void CodeMovingGCEvent() final {}
  void CodeDisableOptEvent(Handle<AbstractCode> code,
                           Handle<SharedFunctionInfo> shared) final {}
  void CodeDeoptEvent(Handle<Code> code, DeoptimizeKind kind, Address pc,
                      int fp_to_sp_delta) final {}
  void CodeDependencyChangeEvent(Handle<Code> code,
                                 Handle<SharedFunctionInfo> sfi,
                                 const char* reason) final {}
  void WeakCodeClearEvent() final;
  bool is_listening_to_code_events() final { return true; }

  // WeakCodeRegistry::Listener
  void OnHeapObjectDeletion(CodeEntry* entry) final;

  base::RecursiveMutex& GetMutex() {
    return interpreter_trampolines_map_mutex_;
  }
  void Clear();
  bool ContainsAddress(Address addr) const;

 private:
  Isolate* isolate_;
  mutable base::RecursiveMutex interpreter_trampolines_map_mutex_;
  std::map<Address, Address> interpreter_trampolines_map_;
  WeakCodeRegistry weak_code_registry_;
  CodeEntryStorage code_entry_storage_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_PROFILER_INTERPRETED_FUNCTIONS_REGISTRY_H_
