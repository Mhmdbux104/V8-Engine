// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_TURBOSHAFT_COMPILATION_JOB_H_
#define V8_COMPILER_TURBOSHAFT_TURBOSHAFT_COMPILATION_JOB_H_

#include "src/codegen/compiler.h"
#include "src/codegen/optimized-compilation-info.h"

namespace v8::internal::compiler::turboshaft {

class TurboshaftCompilationJob : public OptimizedCompilationJob {
 public:
  TurboshaftCompilationJob(OptimizedCompilationInfo* compilation_info,
                           State initial_state)
      : OptimizedCompilationJob("Turboshaft", initial_state),
        compilation_info_(compilation_info) {}

  OptimizedCompilationInfo* compilation_info() const {
    return compilation_info_;
  }

  // Only used for concurrent builtin generation, which needs to be
  // deterministic and reproducible.
  virtual int FinalizeOrder() const { UNREACHABLE(); }

 private:
  OptimizedCompilationInfo* const compilation_info_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_TURBOSHAFT_COMPILATION_JOB_H_
