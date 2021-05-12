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
  bool EnqueueFunction(Handle<JSFunction> function);
  bool ShouldCompileBatch() const;
  int CompileBatch();
  bool MaybeCompileFunction(MaybeHandle<JSFunction> function);
  void ClearBatch();

 private:
  Isolate* isolate_;
  std::vector<WeakHandle<JSFunction>> compilation_queue_;
  int estimated_instruction_size_;
};

}  // namespace baseline
}  // namespace internal
}  // namespace v8

#endif  // V8_BASELINE_BASELINE_BATCH_COMPILATION_H_
