// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/profiler/interpreted-functions-registry.h"

#include "src/objects/shared-function-info-inl.h"
#include "src/profiler/cpu-profiler.h"
#include "src/profiler/profile-generator-inl.h"

namespace v8 {
namespace internal {

void InterpretedFunctionsRegistry::CodeCreateEvent(
    CodeTag tag, Handle<AbstractCode> abstract_code,
    Handle<SharedFunctionInfo> shared, Handle<Name> script_name, int line,
    int column) {
  DCHECK(v8_flags.interpreted_frames_native_stack);

  if (shared->HasInterpreterData()) {
    PtrComprCageBase cage_base(isolate_);
    if (!abstract_code->IsCode(cage_base)) return;
    Handle<Code> code = handle(abstract_code->GetCode(), isolate_);
    if (code->is_builtin() &&
        code->builtin_id() == Builtin::kInterpreterEntryTrampoline) {
      base::RecursiveMutexGuard guard(&interpreter_trampolines_map_mutex_);
      interpreter_trampolines_map_.insert(
          {abstract_code->InstructionStart(cage_base),
           abstract_code->InstructionSize(cage_base)});

      CodeEntry* entry = code_entry_storage_.Create(
          tag, CodeEntry::kEmptyResourceName, CodeEntry::kEmptyResourceName,
          CpuProfileNode::kNoLineNumberInfo,
          CpuProfileNode::kNoColumnNumberInfo, nullptr);
      weak_code_registry_.Track(entry, abstract_code);
    }
  }
}

void InterpretedFunctionsRegistry::CodeMoveEvent(InstructionStream from,
                                                 InstructionStream to) {
  // This should never happen. Code compaction is disabled when an ETW session
  // is running. See MarkCompactCollector::CanCompactCodeSpace().
  DCHECK(false);
}

void InterpretedFunctionsRegistry::WeakCodeClearEvent() {
  DCHECK(v8_flags.interpreted_frames_native_stack);

  weak_code_registry_.Sweep(this);
}

void InterpretedFunctionsRegistry::OnHeapObjectDeletion(CodeEntry* entry) {
  DCHECK(v8_flags.interpreted_frames_native_stack);

  base::RecursiveMutexGuard guard(&interpreter_trampolines_map_mutex_);
  interpreter_trampolines_map_.erase(entry->instruction_start());
  code_entry_storage_.DecRef(entry);
}

bool InterpretedFunctionsRegistry::ContainsAddress(Address addr) const {
  DCHECK(v8_flags.interpreted_frames_native_stack);

  base::RecursiveMutexGuard guard(&interpreter_trampolines_map_mutex_);
  auto it = interpreter_trampolines_map_.upper_bound(addr);
  if (it == interpreter_trampolines_map_.begin()) {
    return false;
  }
  --it;
  Address start_address = it->first;
  Address end_address = start_address + it->second;
  return (addr < end_address);
}

void InterpretedFunctionsRegistry::Clear() {
  base::RecursiveMutexGuard guard(&interpreter_trampolines_map_mutex_);
  interpreter_trampolines_map_.clear();

  const std::vector<CodeEntry*>& code_entries =
      weak_code_registry_.GetCodeEntries();
  for (CodeEntry* entry : code_entries) {
    code_entry_storage_.DecRef(entry);
  }
  weak_code_registry_.Clear();
}

}  // namespace internal
}  // namespace v8
