// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/csa-effects-computation.h"

#include <fstream>

#include "src/codegen/external-reference.h"
#include "src/compiler/turboshaft/opmasks.h"
#include "src/objects/code-inl.h"
#include "src/objects/heap-object-inl.h"
#include "src/utils/ostreams.h"

namespace v8::internal::compiler::turboshaft {

namespace {

bool IsCEntryBuiltin(Builtin builtin) {
  switch (builtin) {
    case Builtin::kCEntry_Return1_ArgvInRegister_NoBuiltinExit:
    case Builtin::kCEntry_Return1_ArgvOnStack_BuiltinExit:
    case Builtin::kCEntry_Return1_ArgvOnStack_NoBuiltinExit:
    case Builtin::kCEntry_Return2_ArgvInRegister_NoBuiltinExit:
    case Builtin::kCEntry_Return2_ArgvOnStack_BuiltinExit:
    case Builtin::kCEntry_Return2_ArgvOnStack_NoBuiltinExit:
      return true;
    default:
      return false;
  }
}

}  // namespace

// Just a wrapper around calls to unify CallOp and TailCallOp.
struct CallView {
  V<CallTarget> target;
  base::Vector<const OpIndex> arguments;

  explicit CallView(const Operation& op) {
    switch (op.opcode) {
      case Opcode::kCall: {
        const CallOp& call = op.Cast<CallOp>();
        this->target = call.callee();
        this->arguments = call.arguments();
        return;
      }
      case Opcode::kTailCall: {
        const TailCallOp& call = op.Cast<TailCallOp>();
        this->target = call.callee();
        this->arguments = call.arguments();
        return;
      }

      default:
        UNREACHABLE();
    }
  }
};

std::optional<Builtin> TryGetBuiltin(V<Any> node, Graph& graph) {
  if (const ConstantOp* target_obj_cst =
          graph.Get(node).TryCast<Opmask::kHeapConstant>()) {
    IndirectHandle<HeapObject> target_obj = target_obj_cst->handle();
    if (IsCode(*target_obj)) {
      IndirectHandle<Code> target_code = Cast<Code>(target_obj);
      if (target_code->is_builtin()) {
        return target_code->builtin_id();
      }
    }
  }
  return {};
}

bool AnalyzeRuntimeCall(V<Any> node, BuiltinCanAllocate* can_allocate,
                        Graph& graph) {
  if (const ConstantOp* cst =
          graph.Get(node).TryCast<Opmask::kExternalConstant>()) {
    ExternalReference reference = cst->external_reference();
    CHECK(!reference.IsIsolateFieldId());

#ifdef USE_SIMULATOR
    const Runtime::Function* fn = Runtime::FunctionForEntry(
        ExternalReference::UnwrapRedirection(reference.address()));
#else
    const Runtime::Function* fn =
        Runtime::FunctionForEntry(reference.address());
#endif

    if (Runtime::kCanTriggerGC[fn->function_id]) {
      *can_allocate = BuiltinCanAllocate::kYes;
      return true;
    } else {
      // Not updating {can_allocate}, since other calls could make it become
      // true.
      return true;
    }
  }
  return false;
}

void AnalyzeCall(CallView call, std::unordered_set<Builtin>& called_builtins,
                 BuiltinCanAllocate* can_allocate, Graph& graph,
                 Builtin current_builtin) {
  if (*can_allocate == BuiltinCanAllocate::kYes) {
    // No need to bother with allocations through builtin calls: this builtin
    // allocates directly.
    return;
  }

  V<CallTarget> target = call.target;
  if (std::optional<Builtin> builtin = TryGetBuiltin(target, graph)) {
    if (*builtin == current_builtin) {
      // Recursive call, no need to record anything.
      return;
    } else if (IsCEntryBuiltin(*builtin)) {
      // The builtin that is being called is the 3rd argument from the end
      // (it's followed by argc and context).
      // TODO: I don't think it's actually always the 3rd argument from the end,
      // cf for instance AdaptorWithBuiltinExitFrame0.
      CHECK_GE(call.arguments.size(), 2);
      V<Any> actual_callee = call.arguments[call.arguments.size() - 3];
      if (AnalyzeRuntimeCall(actual_callee, can_allocate, graph)) {
        return;
      }
    } else {
      called_builtins.insert(*builtin);
      *can_allocate = BuiltinCanAllocate::kMaybeWithBuiltinCall;
      return;
    }
  } else if (graph.Get(target).Is<Opmask::kExternalConstant>()) {
    // External functions cannot allocate without conservative stack scanning.
    return;
  }

  *can_allocate = BuiltinCanAllocate::kYes;
}

void CsaEffectsComputationPhase::Run(PipelineData* data, Zone* temp_zone) {
  // We need to unpark the local heap so that we can look if HeapConstants are
  // builtin code or not.
  UnparkedScopeIfNeeded scope(data->broker());

  Builtin builtin = data->info()->builtin();

  BuiltinCanAllocate can_allocate = BuiltinCanAllocate::kNo;
  std::unordered_set<Builtin> called_builtins;
  for (const Operation& op : data->graph().AllOperations()) {
    switch (op.opcode) {
      case Opcode::kAllocate:
        can_allocate = BuiltinCanAllocate::kYes;
        break;

      case Opcode::kCall:
      case Opcode::kTailCall:
        AnalyzeCall(CallView{op}, called_builtins, &can_allocate, data->graph(),
                    builtin);
        break;

      default:
        break;
    }
  }

  data->isolate()->builtins()->effects_analyzer()->RegisterInitialEffects(
      builtin, BuiltinEffects{can_allocate, called_builtins});
}

void BuiltinsEffectsAnalyzer::RegisterInitialEffects(Builtin builtin,
                                                     BuiltinEffects effects) {
  base::MutexGuard guard(&mutex_);

  size_t builtin_id = static_cast<size_t>(builtin);
  builtins_effects_[builtin_id] = effects;
}

void FinalizeBuiltin(
    Builtin builtin,
    std::array<BuiltinEffects, Builtins::kBuiltinCount>& builtins_effects) {
  BuiltinEffects& effects = builtins_effects[static_cast<size_t>(builtin)];

  if (effects.is_finalized) return;

  if (effects.can_allocate == BuiltinCanAllocate::kUninitialized) {
    // This builtin wasn't compiled with Turbofan; we assume that it can
    // allocate.
    // TODO(dmercadier): for CPP builtins, we could have a mechanism similar as
    // Runtime functions: annotate them with can_allocate/cant_allocate and
    // enforce this with a DisallowGarbageCollection scope.
    effects.can_allocate = BuiltinCanAllocate::kYes;
    effects.is_finalized = true;
    return;
  }

  if (effects.can_allocate != BuiltinCanAllocate::kMaybeWithBuiltinCall) {
    effects.is_finalized = true;
    return;
  }

  for (Builtin callee : effects.callees) {
    BuiltinEffects& callee_effects =
        builtins_effects[static_cast<size_t>(callee)];
    if (!callee_effects.is_finalized) {
      // Note that we rely on builtins not recursviely calling each others. So
      // far, this always hold. If it ever stops holding, then we'll have
      // unbounded recursion here, and we can then think about fixing it.
      FinalizeBuiltin(callee, builtins_effects);
    }
    if (callee_effects.can_allocate == BuiltinCanAllocate::kYes) {
      effects.can_allocate = BuiltinCanAllocate::kYes;
      effects.is_finalized = true;
      return;
    }
  }

  // None of the callees can allocate.
  effects.can_allocate = BuiltinCanAllocate::kNo;
  effects.is_finalized = true;
}

void BuiltinsEffectsAnalyzer::Finalize() {
  CHECK(!is_finalized_);

  for (size_t i = 0; i < builtins_effects_.size(); i++) {
    FinalizeBuiltin(static_cast<Builtin>(i), builtins_effects_);
    CHECK(builtins_effects_[i].is_finalized);
  }

  is_finalized_ = true;
}

void BuiltinsEffectsAnalyzer::write(const char* file) {
  CHECK(is_finalized_);
  CHECK_NOT_NULL(file);

  std::ofstream out(file, std::ios::out);

  out << "// Copyright 2025 the V8 project authors. All rights reserved.\n"
      << "// Use of this source code is governed by a BSD-style license "
         "that can be\n"
      << "// found in the LICENSE file.\n"
      << "\n"
      << "// This file is automatically generated by mksnapshot (more "
         "precisely, it is\n"
      << "// generated by csa-effects-computation.cc). Do not edit "
         "manually.\n"
      << "\n"
      << "#include \"src/base/logging.h\"\n"
      << "#include \"src/builtins/builtins.h\"\n"
      << "\n"
      << "namespace v8::internal {\n"
      << "\n"
      << "bool BuiltinCanAllocate(Builtin builtin) {\n"
      << "  switch (builtin) {\n";

  for (size_t id = 0; id < builtins_effects_.size(); id++) {
    BuiltinEffects effects = builtins_effects_[id];
    out << "    case Builtin::k" << Builtins::name(static_cast<Builtin>(id))
        << ":\n";
    CHECK(effects.is_finalized);
    switch (effects.can_allocate) {
      case BuiltinCanAllocate::kNo:
        out << "      return false;\n";
        break;
      case BuiltinCanAllocate::kYes:
        out << "      return true;\n";
        break;
      case BuiltinCanAllocate::kMaybeWithBuiltinCall:
      case BuiltinCanAllocate::kUninitialized:
        UNREACHABLE();
    }
  }

  out << "    case Builtin::kNoBuiltinId:\n"
      << "      UNREACHABLE();\n"
      << "  }\n"
      << "  UNREACHABLE();\n"
      << "}\n"
      << "\n"
      << "}  // namespace v8::internal\n";

  out.close();
}

}  // namespace v8::internal::compiler::turboshaft
