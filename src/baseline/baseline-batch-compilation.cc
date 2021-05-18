// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/baseline/baseline-batch-compilation.h"

#include "src/baseline/baseline-compiler.h"
#include "src/codegen/compiler.h"
#include "src/execution/isolate.h"
#include "src/handles/global-handles-inl.h"
#include "src/objects/js-function-inl.h"

namespace v8 {
namespace internal {
namespace baseline {

BaselineBatchCompilation::BaselineBatchCompilation(Isolate* isolate)
    : isolate_(isolate), estimated_instruction_size_(0) {}

bool BaselineBatchCompilation::EnqueueFunction(Handle<JSFunction> function) {
  HandleScope scope(isolate_);
  Handle<SharedFunctionInfo> shared(function->shared(), isolate_);
  if (shared->HasBaselineData()) return true;
  if (!CanCompileWithBaseline(isolate_, shared)) return false;
  compilation_queue_.emplace_back(function, isolate_);
  estimated_instruction_size_ += BaselineCompiler::EstimateInstructionSize(
      handle(shared->GetBytecodeArray(isolate_), isolate_));
  if (ShouldCompileBatch()) {
    return CompileBatch() > 0;
  }
  return false;
}

int BaselineBatchCompilation::CompileBatch() {
  HandleScope scope(isolate_);
  CodePageCollectionMemoryModificationScope batch_allocation(isolate_->heap());
  int compiled_count = 0;
  for (auto& function_weak : compilation_queue_) {
    MaybeHandle<JSFunction> maybe_function = function_weak.handle();
    if (MaybeCompileFunction(maybe_function)) ++compiled_count;
  }
  ClearBatch();
  return compiled_count;
}

bool BaselineBatchCompilation::ShouldCompileBatch() const {
  return estimated_instruction_size_ >=
         FLAG_baseline_batch_compilation_threshold;
}

bool BaselineBatchCompilation::MaybeCompileFunction(
    MaybeHandle<JSFunction> function) {
  // Skip functions where the weak reference is no longer valid.
  if (function.is_null()) return false;
  Handle<JSFunction> function_handle = function.ToHandleChecked();
  // Skip functions where the bytecode has been flushed.
  if (!function_handle->shared().is_compiled()) return false;
  IsCompiledScope is_compiled_scope(
      function_handle->shared().is_compiled_scope(isolate_));
  return Compiler::CompileBaseline(
      isolate_, function_handle, Compiler::CLEAR_EXCEPTION, &is_compiled_scope);
}

void BaselineBatchCompilation::ClearBatch() {
  compilation_queue_.clear();
  compilation_queue_.shrink_to_fit();
  estimated_instruction_size_ = 0;
}

}  // namespace baseline
}  // namespace internal
}  // namespace v8
