// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/builtins/builtins.h"
#include "src/codegen/code-stub-assembler.h"
#include "src/deoptimizer/deoptimizer.h"
#include "src/ic/accessor-assembler.h"

namespace v8 {
namespace internal {

#define IC_BUILTIN(Name)                                                \
  void Builtins::Generate_##Name(compiler::CodeAssemblerState* state) { \
    AccessorAssembler assembler(state);                                 \
    assembler.Generate##Name();                                         \
  }

#define IC_BUILTIN_PARAM(BuiltinName, GeneratorName, parameter)                \
  void Builtins::Generate_##BuiltinName(compiler::CodeAssemblerState* state) { \
    AccessorAssembler assembler(state);                                        \
    assembler.Generate##GeneratorName(parameter);                              \
  }

IC_BUILTIN(LoadIC)
IC_BUILTIN(LoadIC_Megamorphic)
IC_BUILTIN(LoadIC_Noninlined)
IC_BUILTIN(LoadIC_NoFeedback)
IC_BUILTIN(LoadICTrampoline)
IC_BUILTIN(LoadICTrampoline_Megamorphic)
IC_BUILTIN(KeyedLoadIC)
IC_BUILTIN(KeyedLoadIC_Megamorphic)
IC_BUILTIN(KeyedLoadIC_PolymorphicName)
IC_BUILTIN(KeyedLoadICTrampoline)
IC_BUILTIN(KeyedLoadICTrampoline_Megamorphic)
IC_BUILTIN(LoadGlobalIC_NoFeedback)
IC_BUILTIN(StoreGlobalIC)
IC_BUILTIN(StoreGlobalICTrampoline)
IC_BUILTIN(StoreIC)
IC_BUILTIN(StoreICTrampoline)
IC_BUILTIN(KeyedStoreIC)
IC_BUILTIN(KeyedStoreICTrampoline)
IC_BUILTIN(StoreInArrayLiteralIC)
IC_BUILTIN(CloneObjectIC)
IC_BUILTIN(CloneObjectIC_Slow)
IC_BUILTIN(KeyedHasIC)
IC_BUILTIN(KeyedHasIC_Megamorphic)
IC_BUILTIN(KeyedHasIC_PolymorphicName)

IC_BUILTIN_PARAM(LoadGlobalIC, LoadGlobalIC, NOT_INSIDE_TYPEOF)
IC_BUILTIN_PARAM(LoadGlobalICInsideTypeof, LoadGlobalIC, INSIDE_TYPEOF)
IC_BUILTIN_PARAM(LoadGlobalICTrampoline, LoadGlobalICTrampoline,
                 NOT_INSIDE_TYPEOF)
IC_BUILTIN_PARAM(LoadGlobalICInsideTypeofTrampoline, LoadGlobalICTrampoline,
                 INSIDE_TYPEOF)

TF_BUILTIN(DynamicMapChecks, CodeStubAssembler) {
  TNode<MaybeObject> weak_feedback =
      ReinterpretCast<MaybeObject>(Parameter(Descriptor::kFeedback));
  TNode<MaybeObject> incoming_map =
      ReinterpretCast<MaybeObject>(Parameter(Descriptor::kMap));
  TNode<Object> handler = CAST(Parameter(Descriptor::kHandler));

  Label wrong_ic_state(this), transitioned_to_megamorphic(this);
  TNode<HeapObject> strong_feedback =
      GetHeapObjectIfStrong(weak_feedback, &wrong_ic_state);
  GotoIfNot(IsWeakFixedArrayMap(LoadMap(strong_feedback)),
            &transitioned_to_megamorphic);
  TNode<WeakFixedArray> feedback = CAST(strong_feedback);
  int kEntrySize = 2;
  TNode<MaybeObject> weak_undefined = MakeWeak(UndefinedConstant());
  Label missing_map(this), wrong_handler(this), all_map_checks_failed(this),
      done(this);
  // This is a hand-crafted loop that iterates backwards and only compares
  // against zero at the end, since we already know that we will have at least a
  // single entry in the {feedback} array anyways.
  for (int i = 0; i < FLAG_max_polymorphic_map_count; i++) {
    Label next_map(this);
    // TODO(gsathya): Make this offset calc compile time constant
    TNode<MaybeObject> maybe_cached_map =
        LoadWeakFixedArrayElement(feedback, IntPtrConstant(i * kEntrySize));
    GotoIf(TaggedEqual(maybe_cached_map, weak_undefined), &missing_map);

    TNode<BoolT> map_check = TaggedEqual(maybe_cached_map, incoming_map);
    if (i < FLAG_max_polymorphic_map_count - 1) {
      GotoIfNot(map_check, &next_map);
    } else {
      CHECK(i == FLAG_max_polymorphic_map_count - 1);
      GotoIfNot(map_check, &all_map_checks_failed);
    }

    // TODO(gsathya): Make this offset calc compile time constant
    TNode<MaybeObject> maybe_handler =
        LoadWeakFixedArrayElement(feedback, IntPtrConstant(i * kEntrySize + 1));
    GotoIfNot(TaggedEqual(maybe_handler, handler), &wrong_handler);
    Goto(&done);

    if (i < FLAG_max_polymorphic_map_count - 1) {
      BIND(&next_map);
    }
  }

  BIND(&done);
  Return(SmiConstant(0));

  BIND(&missing_map);
  Return(SmiConstant(static_cast<uint8_t>(DeoptimizeReason::kMissingMap)));

  BIND(&all_map_checks_failed);
  Return(
      SmiConstant(static_cast<uint8_t>(DeoptimizeReason::kAllMapChecksFailed)));

  BIND(&wrong_handler);
  Return(SmiConstant(static_cast<uint8_t>(DeoptimizeReason::kWrongHandler)));

  BIND(&wrong_ic_state);
  Return(SmiConstant(static_cast<uint8_t>(DeoptimizeReason::kWrongICState)));

  BIND(&transitioned_to_megamorphic);
  Return(SmiConstant(
      static_cast<uint8_t>(DeoptimizeReason::kTransitionedToMegamorphicIC)));
}
}  // namespace internal
}  // namespace v8
