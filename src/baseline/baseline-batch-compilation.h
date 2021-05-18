// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASELINE_BASELINE_BATCH_COMPILATION_H_
#define V8_BASELINE_BASELINE_BATCH_COMPILATION_H_

#include "src/handles/global-handles.h"
#include "src/handles/handles.h"

namespace v8 {
namespace internal {
namespace baseline {

class BaselineBatchCompilation {
 public:
  explicit BaselineBatchCompilation(Isolate* isolate);
  // Enqueues |function| for compilation.
  // Returns true if the function is compiled (either it was compiled already,
  // or the current batch including the function was just compiled).
  bool EnqueueFunction(Handle<JSFunction> function);

 private:
  // Returns true if the current batch exceeds the threshold and should be
  // compiled.
  bool ShouldCompileBatch() const;

  // Compiles the current batch and returns the number of functions compiled.
  int CompileBatch();

  // Tries to compile |function|. Returns false if compilation was not possible
  // (e.g. bytecode was fushed, weak handle no longer valid, ...).
  bool MaybeCompileFunction(MaybeHandle<JSFunction> function);

  // Resets the current batch.
  void ClearBatch();

  Isolate* isolate_;

  // Weak handles to functions enqueues for current batch.
  std::vector<WeakHandle<JSFunction>> compilation_queue_;

  // Estimated insturction size of current batch.
  int estimated_instruction_size_;
};

}  // namespace baseline
}  // namespace internal
}  // namespace v8

#endif  // V8_BASELINE_BASELINE_BATCH_COMPILATION_H_
