// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_CSA_EFFECTS_COMPUTATION_PHASE_H_
#define V8_COMPILER_TURBOSHAFT_CSA_EFFECTS_COMPUTATION_PHASE_H_

#include "src/compiler/turboshaft/phase.h"

namespace v8::internal::compiler::turboshaft {

enum class BuiltinCanAllocate { kUninitialized, kNo, kYes, kMaybeWithBuiltinCall };

struct BuiltinEffects {
  BuiltinCanAllocate can_allocate = BuiltinCanAllocate::kUninitialized;
  std::unordered_set<Builtin> callees;
  bool is_finalized = false;
};

class BuiltinsEffectsAnalyzer {
public:
  void RegisterInitialEffects(Builtin builtin, BuiltinEffects effects);

  void Finalize();

  void write(const char* file);

  bool is_finalized() const { return is_finalized_; }

 private:
  std::vector<BuiltinEffects> builtins_effects_;
  bool is_finalized_ = false;

  // Since builtins can be generated in parallel, updating {builtins_effects_}
  // is protected by a mutex.
  base::Mutex mutex_;
};


struct CsaEffectsComputationPhase {
  DECL_TURBOSHAFT_PHASE_CONSTANTS(CsaEffectsComputation)

  void Run(PipelineData* data, Zone* temp_zone);
};

}  // namespace v8::internal::compiler::turboshaft

#endif  //  V8_COMPILER_TURBOSHAFT_CSA_EFFECTS_COMPUTATION_PHASE_H_