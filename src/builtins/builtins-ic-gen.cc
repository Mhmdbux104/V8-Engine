// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/builtins/builtins.h"
#include "src/codegen/code-stub-assembler.h"
#include "src/ic/accessor-assembler.h"
#include "src/objects/feedback-vector.h"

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
IC_BUILTIN(LoadSuperIC)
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
  TNode<HeapObject> feedback = CAST(Parameter(Descriptor::kFeedback));
  TNode<Map> incoming_map = CAST(Parameter(Descriptor::kMap));
  TNode<Object> incoming_handler = CAST(Parameter(Descriptor::kHandler));

  Label deoptimize(this), bailout(this), done(this);
  GotoIfNot(IsWeakFixedArrayMap(LoadMap(feedback)), &deoptimize);
  TNode<WeakFixedArray> polymorphic_array = CAST(feedback);

  // Load the {feedback} array length.
  TNode<IntPtrT> length = LoadAndUntagWeakFixedArrayLength(polymorphic_array);
  CSA_ASSERT(this, IntPtrLessThanOrEqual(
                       IntPtrConstant(FeedbackIterator::SizeFor(1)), length));

  Label len4(this), len3(this), len2(this), len1(this);
  Label* labels[] = {&len1, &len2, &len3, &len4};

  GotoIf(IntPtrLessThanOrEqual(IntPtrConstant(FeedbackIterator::SizeFor(4)),
                               length),
         labels[3]);
  GotoIf(IntPtrEqual(IntPtrConstant(FeedbackIterator::SizeFor(3)), length),
         labels[2]);
  GotoIf(IntPtrEqual(IntPtrConstant(FeedbackIterator::SizeFor(2)), length),
         labels[1]);
  GotoIf(IntPtrEqual(IntPtrConstant(FeedbackIterator::SizeFor(1)), length),
         labels[0]);

  Unreachable();

  for (int i = arraysize(labels) - 1; i >= 0; i--) {
    BIND(labels[i]);
    {
      // TODO(gsathya): Make new LoadWeakFixedArrayElement that takes an
      // int, not an IntPtr.
      TNode<MaybeObject> maybe_cached_map = LoadWeakFixedArrayElement(
          polymorphic_array,
          IntPtrConstant(FeedbackIterator::MapIndexForEntry(i)));
      CSA_ASSERT(this, IsWeakOrCleared(maybe_cached_map));
      TNode<BoolT> map_check =
          IsWeakReferenceTo(maybe_cached_map, incoming_map);
      if (i > 0) {
        GotoIfNot(map_check, labels[i - 1]);
      } else {
        GotoIfNot(map_check, &bailout);
      }

      // TODO(gsathya): Make new LoadWeakFixedArrayElement that takes an
      // int, not an IntPtr.
      TNode<MaybeObject> handler = LoadWeakFixedArrayElement(
          polymorphic_array,
          IntPtrConstant(FeedbackIterator::HandlerIndexForEntry(i)));
      GotoIfNot(TaggedEqual(handler, incoming_handler), &deoptimize);
      Goto(&done);
    }
  }

  BIND(&done);
  { Return(IntPtrConstant(0)); }

  BIND(&bailout);
  { Return(IntPtrConstant(1)); }

  BIND(&deoptimize);
  { Return(IntPtrConstant(2)); }
}

}  // namespace internal
}  // namespace v8
