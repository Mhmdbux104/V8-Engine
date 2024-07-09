// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CODEGEN_CODE_STUB_ASSEMBLER_INL_H_
#define V8_CODEGEN_CODE_STUB_ASSEMBLER_INL_H_

#include <functional>

#include "src/builtins/builtins-constructor-gen.h"
#include "src/builtins/builtins-inl.h"
#include "src/codegen/code-stub-assembler.h"
#include "src/common/globals.h"

namespace v8 {
namespace internal {

template <typename TCallable, class... TArgs>
TNode<Object> CodeStubAssembler::Call(TNode<Context> context,
                                      TNode<TCallable> callable,
                                      ConvertReceiverMode mode,
                                      TNode<Object> receiver, TArgs... args) {
  static_assert(std::is_same<Object, TCallable>::value ||
                std::is_base_of<HeapObject, TCallable>::value);
  static_assert(!std::is_base_of<JSFunction, TCallable>::value,
                "Use CallFunction() when the callable is a JSFunction.");

  if (IsUndefinedConstant(receiver) || IsNullConstant(receiver)) {
    DCHECK_NE(mode, ConvertReceiverMode::kNotNullOrUndefined);
    return CallJS(Builtins::Call(ConvertReceiverMode::kNullOrUndefined),
                  context, callable, /* new_target */ {}, receiver, args...);
  }
  DCheckReceiver(mode, receiver);
  return CallJS(Builtins::Call(mode), context, callable,
                /* new_target */ {}, receiver, args...);
}

template <typename TCallable, class... TArgs>
TNode<Object> CodeStubAssembler::Call(TNode<Context> context,
                                      TNode<TCallable> callable,
                                      TNode<JSReceiver> receiver,
                                      TArgs... args) {
  return Call(context, callable, ConvertReceiverMode::kNotNullOrUndefined,
              receiver, args...);
}

template <typename TCallable, class... TArgs>
TNode<Object> CodeStubAssembler::Call(TNode<Context> context,
                                      TNode<TCallable> callable,
                                      TNode<Object> receiver, TArgs... args) {
  return Call(context, callable, ConvertReceiverMode::kAny, receiver, args...);
}

template <class... TArgs>
TNode<Object> CodeStubAssembler::CallFunction(TNode<Context> context,
                                              TNode<JSFunction> callable,
                                              ConvertReceiverMode mode,
                                              TNode<Object> receiver,
                                              TArgs... args) {
  if (IsUndefinedConstant(receiver) || IsNullConstant(receiver)) {
    DCHECK_NE(mode, ConvertReceiverMode::kNotNullOrUndefined);
    return CallJS(Builtins::CallFunction(ConvertReceiverMode::kNullOrUndefined),
                  context, callable, /* new_target */ {}, receiver, args...);
  }
  DCheckReceiver(mode, receiver);
  return CallJS(Builtins::CallFunction(mode), context, callable,
                /* new_target */ {}, receiver, args...);
}

template <class... TArgs>
TNode<Object> CodeStubAssembler::CallFunction(TNode<Context> context,
                                              TNode<JSFunction> callable,
                                              TNode<JSReceiver> receiver,
                                              TArgs... args) {
  return CallFunction(context, callable,
                      ConvertReceiverMode::kNotNullOrUndefined, receiver,
                      args...);
}

template <class... TArgs>
TNode<Object> CodeStubAssembler::CallFunction(TNode<Context> context,
                                              TNode<JSFunction> callable,
                                              TNode<Object> receiver,
                                              TArgs... args) {
  return CallFunction(context, callable, ConvertReceiverMode::kAny, receiver,
                      args...);
}

template <typename Function>
TNode<Object> CodeStubAssembler::FastCloneJSObject(
    TNode<HeapObject> object, TNode<Map> source_map, TNode<Map> target_map,
    const Function& materialize_target, bool target_is_new) {
  Label done_copy_properties(this), done_copy_elements(this);

  // Next to the trivial case above the IC supports only JSObjects.
  // TODO(olivf): To support JSObjects other than JS_OBJECT_TYPE we need to
  // initialize the the in-object properties below in
  // `AllocateJSObjectFromMap`.
  CSA_DCHECK(this, InstanceTypeEqual(LoadInstanceType(object), JS_OBJECT_TYPE));
  CSA_DCHECK(this, IsStrong(TNode<MaybeObject>(target_map)));
  CSA_DCHECK(
      this, InstanceTypeEqual(LoadMapInstanceType(target_map), JS_OBJECT_TYPE));

  TVARIABLE(HeapObject, var_properties, EmptyFixedArrayConstant());
  TVARIABLE(FixedArray, var_elements, EmptyFixedArrayConstant());

  // Copy the PropertyArray backing store. The source PropertyArray
  // must be either an Smi, or a PropertyArray.
  TNode<Object> source_properties =
      LoadObjectField(object, JSObject::kPropertiesOrHashOffset);
  {
    GotoIf(TaggedIsSmi(source_properties), &done_copy_properties);
    GotoIf(IsEmptyFixedArray(source_properties), &done_copy_properties);

    // This fastcase requires that the source object has fast properties.
    TNode<PropertyArray> source_property_array = CAST(source_properties);

    TNode<IntPtrT> length = LoadPropertyArrayLength(source_property_array);
    GotoIf(IntPtrEqual(length, IntPtrConstant(0)), &done_copy_properties);

    TNode<PropertyArray> property_array = AllocatePropertyArray(length);
    FillPropertyArrayWithUndefined(property_array, IntPtrConstant(0), length);
    CopyPropertyArrayValues(source_property_array, property_array, length,
                            SKIP_WRITE_BARRIER, DestroySource::kNo);
    var_properties = property_array;
  }

  Goto(&done_copy_properties);
  BIND(&done_copy_properties);

  TNode<FixedArrayBase> source_elements = LoadElements(CAST(object));
  GotoIf(TaggedEqual(source_elements, EmptyFixedArrayConstant()),
         &done_copy_elements);
  var_elements = CAST(CloneFixedArray(
      source_elements, ExtractFixedArrayFlag::kAllFixedArraysDontCopyCOW));

  Goto(&done_copy_elements);
  BIND(&done_copy_elements);

  TNode<JSReceiver> target = materialize_target(
      target_map, var_properties.value(), var_elements.value());

  // Lastly, clone any in-object properties.
  TNode<IntPtrT> target_inobject_properties_start =
      LoadMapInobjectPropertiesStartInWords(target_map);
  TNode<IntPtrT> inobject_properties_start =
      LoadMapInobjectPropertiesStartInWords(source_map);
  TNode<IntPtrT> field_offset_difference = TimesTaggedSize(
      IntPtrSub(target_inobject_properties_start, inobject_properties_start));

  TNode<IntPtrT> used_instance_size = MapUsedInstanceSizeInWords(source_map);
  TVARIABLE(BoolT, has_heap_number, BoolConstant(false));

  // 1) Copy all used entries.
  Label done_inobject(this);
  auto EmitCopyLoop = [&](bool write_barrier) {
    BuildFastLoop<IntPtrT>(
        VariableList({&has_heap_number}, zone()), inobject_properties_start,
        used_instance_size,
        [&](TNode<IntPtrT> field_index) {
          TNode<IntPtrT> field_offset = TimesTaggedSize(field_index);
          TNode<Object> field = LoadObjectField(object, field_offset);
          TNode<IntPtrT> result_offset =
              IntPtrSub(field_offset, field_offset_difference);
          Label no_heap_number(this);
          GotoIf(TaggedIsSmi(field), &no_heap_number);

          GotoIfNot(IsHeapNumber(CAST(field)), &no_heap_number);
          has_heap_number = BoolConstant(true);
          Goto(&no_heap_number);

          BIND(&no_heap_number);
          if (write_barrier) {
            StoreObjectField(target, result_offset, field);
          } else {
            StoreObjectFieldNoWriteBarrier(target, result_offset,
                                           ReinterpretCast<TaggedT>(field));
          }
        },
        1, LoopUnrollingMode::kYes, IndexAdvanceMode::kPost);
  };

  if (!target_is_new) {
    Label if_no_write_barrier(this),
        if_needs_write_barrier(this, Label::kDeferred);

    TNode<BoolT> needs_write_barrier = IsPageFlagReset(
        BitcastTaggedToWord(target), MemoryChunk::kIsInYoungGenerationMask);
    Branch(needs_write_barrier, &if_needs_write_barrier, &if_no_write_barrier);

    BIND(&if_needs_write_barrier);
    EmitCopyLoop(true);

    Goto(&done_inobject);
    BIND(&if_no_write_barrier);
  }

  EmitCopyLoop(false);
  Goto(&done_inobject);

  // 2) Write fillers into unused properties.
  BIND(&done_inobject);
  TNode<IntPtrT> target_instance_size = LoadMapInstanceSizeInWords(target_map);
#ifdef DEBUG
  TNode<IntPtrT> instance_size = LoadMapInstanceSizeInWords(source_map);
  CSA_DCHECK(this, IntPtrGreaterThanOrEqual(instance_size, used_instance_size));
  CSA_DCHECK(
      this,
      IntPtrGreaterThanOrEqual(
          IntPtrSub(target_instance_size, target_inobject_properties_start),
          IntPtrSub(used_instance_size, inobject_properties_start)));
#endif  // DEBUG

  TNode<IntPtrT> filler_start =
      IntPtrSub(TimesTaggedSize(used_instance_size), field_offset_difference);
  TNode<IntPtrT> filler_end = TimesTaggedSize(target_instance_size);
  BuildFastLoop<IntPtrT>(
      filler_start, filler_end,
      [&](TNode<IntPtrT> field_offset) {
        StoreObjectField(target, field_offset,
                         LoadRoot(RootIndex::kOnePointerFillerMap));
      },
      kTaggedSize, LoopUnrollingMode::kNo, IndexAdvanceMode::kPost);

  // 3) Duplicate heap number boxes if needed.
  // We need to go through the {object} again here and properly clone
  // them. We use a second loop here to ensure that the GC (and heap
  // verifier) always sees properly initialized objects, i.e. never
  // hits undefined values in double fields.
  Label heap_number_copy_done(this);
  GotoIfNot(has_heap_number.value(), &heap_number_copy_done);
  ConstructorBuiltinsAssembler(state()).CopyMutableHeapNumbersInObject(
      target, TimesTaggedSize(target_inobject_properties_start), filler_start);
  Goto(&heap_number_copy_done);
  BIND(&heap_number_copy_done);

  return target;
}

}  // namespace internal
}  // namespace v8
#endif  // V8_CODEGEN_CODE_STUB_ASSEMBLER_INL_H_
