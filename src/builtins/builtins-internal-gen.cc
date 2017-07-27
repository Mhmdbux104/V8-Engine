// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/builtins/builtins.h"
#include "src/code-stub-assembler.h"
#include "src/macro-assembler.h"
#include "src/runtime/runtime.h"

namespace v8 {
namespace internal {

// -----------------------------------------------------------------------------
// Interrupt and stack checks.

void Builtins::Generate_InterruptCheck(MacroAssembler* masm) {
  masm->TailCallRuntime(Runtime::kInterrupt);
}

void Builtins::Generate_StackCheck(MacroAssembler* masm) {
  masm->TailCallRuntime(Runtime::kStackGuard);
}

// -----------------------------------------------------------------------------
// TurboFan support builtins.

TF_BUILTIN(CopyFastSmiOrObjectElements, CodeStubAssembler) {
  Node* object = Parameter(Descriptor::kObject);

  // Load the {object}s elements.
  Node* source = LoadObjectField(object, JSObject::kElementsOffset);

  ParameterMode mode = OptimalParameterMode();
  Node* length = TaggedToParameter(LoadFixedArrayBaseLength(source), mode);

  // Check if we can allocate in new space.
  ElementsKind kind = PACKED_ELEMENTS;
  int max_elements = FixedArrayBase::GetMaxLengthForNewSpaceAllocation(kind);
  Label if_newspace(this), if_oldspace(this);
  Branch(UintPtrOrSmiLessThan(length, IntPtrOrSmiConstant(max_elements, mode),
                              mode),
         &if_newspace, &if_oldspace);

  BIND(&if_newspace);
  {
    Node* target = AllocateFixedArray(kind, length, mode);
    CopyFixedArrayElements(kind, source, target, length, SKIP_WRITE_BARRIER,
                           mode);
    StoreObjectField(object, JSObject::kElementsOffset, target);
    Return(target);
  }

  BIND(&if_oldspace);
  {
    Node* target = AllocateFixedArray(kind, length, mode, kPretenured);
    CopyFixedArrayElements(kind, source, target, length, UPDATE_WRITE_BARRIER,
                           mode);
    StoreObjectField(object, JSObject::kElementsOffset, target);
    Return(target);
  }
}

TF_BUILTIN(GrowFastDoubleElements, CodeStubAssembler) {
  Node* object = Parameter(Descriptor::kObject);
  Node* key = Parameter(Descriptor::kKey);
  Node* context = Parameter(Descriptor::kContext);

  Label runtime(this, Label::kDeferred);
  Node* elements = LoadElements(object);
  elements = TryGrowElementsCapacity(object, elements, PACKED_DOUBLE_ELEMENTS,
                                     key, &runtime);
  Return(elements);

  BIND(&runtime);
  TailCallRuntime(Runtime::kGrowArrayElements, context, object, key);
}

TF_BUILTIN(GrowFastSmiOrObjectElements, CodeStubAssembler) {
  Node* object = Parameter(Descriptor::kObject);
  Node* key = Parameter(Descriptor::kKey);
  Node* context = Parameter(Descriptor::kContext);

  Label runtime(this, Label::kDeferred);
  Node* elements = LoadElements(object);
  elements =
      TryGrowElementsCapacity(object, elements, PACKED_ELEMENTS, key, &runtime);
  Return(elements);

  BIND(&runtime);
  TailCallRuntime(Runtime::kGrowArrayElements, context, object, key);
}

TF_BUILTIN(NewUnmappedArgumentsElements, CodeStubAssembler) {
  Node* frame = Parameter(Descriptor::kFrame);
  Node* length = SmiToWord(Parameter(Descriptor::kLength));

  // Check if we can allocate in new space.
  ElementsKind kind = PACKED_ELEMENTS;
  int max_elements = FixedArray::GetMaxLengthForNewSpaceAllocation(kind);
  Label if_newspace(this), if_oldspace(this, Label::kDeferred);
  Branch(IntPtrLessThan(length, IntPtrConstant(max_elements)), &if_newspace,
         &if_oldspace);

  BIND(&if_newspace);
  {
    // Prefer EmptyFixedArray in case of non-positive {length} (the {length}
    // can be negative here for rest parameters).
    Label if_empty(this), if_notempty(this);
    Branch(IntPtrLessThanOrEqual(length, IntPtrConstant(0)), &if_empty,
           &if_notempty);

    BIND(&if_empty);
    Return(EmptyFixedArrayConstant());

    BIND(&if_notempty);
    {
      // Allocate a FixedArray in new space.
      Node* result = AllocateFixedArray(kind, length);

      // Compute the effective {offset} into the {frame}.
      Node* offset = IntPtrAdd(length, IntPtrConstant(1));

      // Copy the parameters from {frame} (starting at {offset}) to {result}.
      VARIABLE(var_index, MachineType::PointerRepresentation());
      Label loop(this, &var_index), done_loop(this);
      var_index.Bind(IntPtrConstant(0));
      Goto(&loop);
      BIND(&loop);
      {
        // Load the current {index}.
        Node* index = var_index.value();

        // Check if we are done.
        GotoIf(WordEqual(index, length), &done_loop);

        // Load the parameter at the given {index}.
        Node* value = Load(MachineType::AnyTagged(), frame,
                           TimesPointerSize(IntPtrSub(offset, index)));

        // Store the {value} into the {result}.
        StoreFixedArrayElement(result, index, value, SKIP_WRITE_BARRIER);

        // Continue with next {index}.
        var_index.Bind(IntPtrAdd(index, IntPtrConstant(1)));
        Goto(&loop);
      }

      BIND(&done_loop);
      Return(result);
    }
  }

  BIND(&if_oldspace);
  {
    // Allocate in old space (or large object space).
    TailCallRuntime(Runtime::kNewArgumentsElements, NoContextConstant(),
                    BitcastWordToTagged(frame), SmiFromWord(length));
  }
}

TF_BUILTIN(ReturnReceiver, CodeStubAssembler) {
  Return(Parameter(Descriptor::kReceiver));
}

class RecordWriteHelper {
 public:
  using Node = compiler::Node;

  RecordWriteHelper(CodeStubAssembler& _casm, Isolate* _isolate)
      : casm(_casm), isolate(_isolate) {}

  Node* IsMarking() {
    Node* state_addr = casm.ExternalConstant(
        ExternalReference::incremental_marking_state_address(isolate));
    Node* state = casm.Load(MachineType::Int32(), state_addr);
    return casm.Int32GreaterThanOrEqual(
        state, casm.Int32Constant(IncrementalMarking::MARKING));
  }

  Node* IsCompacting() {
    Node* is_compacting_addr = casm.ExternalConstant(
        ExternalReference::incremental_marking_is_compacting_address(isolate));
    // apparently, Bool() fires unreachable code assertion
    return casm.Load(MachineType::Int8(), is_compacting_addr);
  }

  Node* HasMask(Node* object, int mask) {
    Node* page =
        casm.WordAnd(object, casm.IntPtrConstant(~Page::kPageAlignmentMask));
    Node* flags = casm.Load(MachineType::Pointer(), page,
                            casm.IntPtrConstant(MemoryChunk::kFlagsOffset));
    return casm.WordNotEqual(casm.WordAnd(flags, casm.IntPtrConstant(mask)),
                             casm.IntPtrConstant(0));
  }

  Node* IsBlack(Node* object) {
    Node* bitmap;
    Node* mask;
    get_mark_bits(object, &bitmap, &mask);
    return casm.WordEqual(
        casm.WordAnd(casm.Load(MachineType::Pointer(), bitmap,
                               casm.IntPtrConstant(MemoryChunk::kHeaderSize)),
                     mask),
        mask);
  }

  Node* IsWhite(Node* object) {
    Node* bitmap;
    Node* mask;
    get_mark_bits(object, &bitmap, &mask);
    return casm.WordEqual(
        casm.WordAnd(casm.Load(MachineType::Pointer(), bitmap,
                               casm.IntPtrConstant(MemoryChunk::kHeaderSize)),
                     mask),
        casm.IntPtrConstant(0));
  }

  void get_mark_bits(Node* object, Node** bitmap, Node** mask) {
    Node* r0;
    r0 = casm.WordAnd(object, casm.IntPtrConstant(~Page::kPageAlignmentMask));

    int shift =
        Bitmap::kBitsPerCellLog2 + kPointerSizeLog2 - Bitmap::kBytesPerCellLog2;
    Node* r1;
    r1 = casm.WordShr(object, casm.IntPtrConstant(shift));
    r1 = casm.WordAnd(r1,
                      casm.IntPtrConstant((Page::kPageAlignmentMask >> shift) &
                                          ~(Bitmap::kBytesPerCell - 1)));
    *bitmap = casm.IntPtrAdd(r0, r1);
    r1 = casm.WordShr(object, casm.IntPtrConstant(kPointerSizeLog2));
    r1 = casm.WordAnd(r1,
                      casm.IntPtrConstant((1 << Bitmap::kBitsPerCellLog2) - 1));
    // it seems that cl is automatically used, so no manual masking is needed
    // casm.WordAnd(r1, casm.IntPtrConstant((1 << kBitsPerByte) - 1)));
    *mask = casm.WordShl(casm.IntPtrConstant(3), r1);
  }

 private:
  CodeStubAssembler& casm;
  Isolate* isolate;
};

TF_BUILTIN(RecordWrite, CodeStubAssembler) {
  Node* object = BitcastTaggedToWord(Parameter(Descriptor::kObject));
  Node* slot = BitcastTaggedToWord(Parameter(Descriptor::kSlot));
  Node* isolate = BitcastTaggedToWord(Parameter(Descriptor::kIsolate));
  Node* function;
  // for some reason, the compiler isnt happy with None as void type
  MachineType voidType = MachineType::Int32();
  RecordWriteHelper rw(*this, this->isolate());

  Label test_cross_gen(this);
  Label store_buffer_exit(this), store_buffer_incremental_wb(this);
  Label incremental_wb(this);
  Label exit(this);

  Branch(rw.IsMarking(), &test_cross_gen, &store_buffer_exit);

  BIND(&test_cross_gen);
  {
    Node* value = Load(MachineType::Pointer(), slot);
    Node* value_in_new_space =
        rw.HasMask(value, MemoryChunk::kIsInNewSpaceMask);
    GotoIfNot(value_in_new_space, &incremental_wb);

    Node* object_in_new_space =
        rw.HasMask(object, MemoryChunk::kIsInNewSpaceMask);
    GotoIf(object_in_new_space, &incremental_wb);

    Goto(&store_buffer_incremental_wb);
  }

  BIND(&store_buffer_exit);
  {
    Node* store_buffer_top_addr =
        ExternalConstant(ExternalReference::store_buffer_top(this->isolate()));
    Node* store_buffer_top =
        Load(MachineType::Pointer(), store_buffer_top_addr);
    StoreNoWriteBarrier(MachineType::PointerRepresentation(), store_buffer_top,
                        slot);
    Node* new_store_buffer_top =
        IntPtrAdd(store_buffer_top, IntPtrConstant(kPointerSize));
    StoreNoWriteBarrier(MachineType::PointerRepresentation(),
                        store_buffer_top_addr, new_store_buffer_top);

    Node* test = WordAnd(new_store_buffer_top,
                         IntPtrConstant(StoreBuffer::kStoreBufferMask));

    Label store_buffer_exit_overflow(this);
    Branch(WordEqual(test, IntPtrConstant(0)), &store_buffer_exit_overflow,
           &exit);

    BIND(&store_buffer_exit_overflow);
    {
      function = ExternalConstant(
          ExternalReference::store_buffer_overflow_function(this->isolate()));
      CallCFunction1(voidType, MachineType::Pointer(), function, isolate);
      Goto(&exit);
    }
  }

  BIND(&store_buffer_incremental_wb);
  {
    Node* store_buffer_top_addr =
        ExternalConstant(ExternalReference::store_buffer_top(this->isolate()));
    Node* store_buffer_top =
        Load(MachineType::Pointer(), store_buffer_top_addr);
    StoreNoWriteBarrier(MachineType::PointerRepresentation(), store_buffer_top,
                        slot);
    Node* new_store_buffer_top =
        IntPtrAdd(store_buffer_top, IntPtrConstant(kPointerSize));
    StoreNoWriteBarrier(MachineType::PointerRepresentation(),
                        store_buffer_top_addr, new_store_buffer_top);

    Node* test = WordAnd(new_store_buffer_top,
                         IntPtrConstant(StoreBuffer::kStoreBufferMask));

    Label store_buffer_incremental_wb_overflow(this);
    Branch(WordEqual(test, IntPtrConstant(0)),
           &store_buffer_incremental_wb_overflow, &incremental_wb);

    BIND(&store_buffer_incremental_wb_overflow);
    {
      function = ExternalConstant(
          ExternalReference::store_buffer_overflow_function(this->isolate()));
      CallCFunction1(voidType, MachineType::Pointer(), function, isolate);
      Goto(&incremental_wb);
    }
  }

  BIND(&incremental_wb);
  {
    Label call_incremental_wb(this);

#ifndef V8_CONCURRENT_MARKING
    GotoIfNot(rw.IsBlack(object), &exit);
#endif

    Label condition_1(this);
    Label condition_2(this);

    // There are two cases we need to call incremental_wb
    Node* value = Load(MachineType::Pointer(), slot);

    // 1) value_is_white
    GotoIf(rw.IsWhite(value), &call_incremental_wb);

    // 2) is_compacting && value_in_EC && obj_isnt_skip
    GotoIfNot(rw.IsCompacting(), &exit);
    GotoIfNot(rw.HasMask(value, MemoryChunk::kEvacuationCandidateMask), &exit);
    GotoIf(rw.HasMask(object, MemoryChunk::kSkipEvacuationSlotsRecordingMask),
           &exit);

    Goto(&call_incremental_wb);

    BIND(&call_incremental_wb);
    {
      function = ExternalConstant(
          ExternalReference::incremental_marking_record_write_function(
              this->isolate()));
      CallCFunction3(voidType, MachineType::Pointer(), MachineType::Pointer(),
                     MachineType::Pointer(), function, object, slot, isolate);
      Goto(&exit);
    }
  }

  BIND(&exit);
  Return(TrueConstant());
}

class DeletePropertyBaseAssembler : public CodeStubAssembler {
 public:
  explicit DeletePropertyBaseAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

  void DeleteDictionaryProperty(Node* receiver, Node* properties, Node* name,
                                Node* context, Label* dont_delete,
                                Label* notfound) {
    VARIABLE(var_name_index, MachineType::PointerRepresentation());
    Label dictionary_found(this, &var_name_index);
    NameDictionaryLookup<NameDictionary>(properties, name, &dictionary_found,
                                         &var_name_index, notfound);

    BIND(&dictionary_found);
    Node* key_index = var_name_index.value();
    Node* details =
        LoadDetailsByKeyIndex<NameDictionary>(properties, key_index);
    GotoIf(IsSetWord32(details, PropertyDetails::kAttributesDontDeleteMask),
           dont_delete);
    // Overwrite the entry itself (see NameDictionary::SetEntry).
    Node* filler = TheHoleConstant();
    DCHECK(Heap::RootIsImmortalImmovable(Heap::kTheHoleValueRootIndex));
    StoreFixedArrayElement(properties, key_index, filler, SKIP_WRITE_BARRIER);
    StoreValueByKeyIndex<NameDictionary>(properties, key_index, filler,
                                         SKIP_WRITE_BARRIER);
    StoreDetailsByKeyIndex<NameDictionary>(properties, key_index,
                                           SmiConstant(0));

    // Update bookkeeping information (see NameDictionary::ElementRemoved).
    Node* nof = GetNumberOfElements<NameDictionary>(properties);
    Node* new_nof = SmiSub(nof, SmiConstant(1));
    SetNumberOfElements<NameDictionary>(properties, new_nof);
    Node* num_deleted = GetNumberOfDeletedElements<NameDictionary>(properties);
    Node* new_deleted = SmiAdd(num_deleted, SmiConstant(1));
    SetNumberOfDeletedElements<NameDictionary>(properties, new_deleted);

    // Shrink the dictionary if necessary (see NameDictionary::Shrink).
    Label shrinking_done(this);
    Node* capacity = GetCapacity<NameDictionary>(properties);
    GotoIf(SmiGreaterThan(new_nof, SmiShr(capacity, 2)), &shrinking_done);
    GotoIf(SmiLessThan(new_nof, SmiConstant(16)), &shrinking_done);
    CallRuntime(Runtime::kShrinkPropertyDictionary, context, receiver);
    Goto(&shrinking_done);
    BIND(&shrinking_done);

    Return(TrueConstant());
  }
};

TF_BUILTIN(DeleteProperty, DeletePropertyBaseAssembler) {
  Node* receiver = Parameter(Descriptor::kObject);
  Node* key = Parameter(Descriptor::kKey);
  Node* language_mode = Parameter(Descriptor::kLanguageMode);
  Node* context = Parameter(Descriptor::kContext);

  VARIABLE(var_index, MachineType::PointerRepresentation());
  VARIABLE(var_unique, MachineRepresentation::kTagged, key);
  Label if_index(this), if_unique_name(this), if_notunique(this),
      if_notfound(this), slow(this);

  GotoIf(TaggedIsSmi(receiver), &slow);
  Node* receiver_map = LoadMap(receiver);
  Node* instance_type = LoadMapInstanceType(receiver_map);
  GotoIf(Int32LessThanOrEqual(instance_type,
                              Int32Constant(LAST_CUSTOM_ELEMENTS_RECEIVER)),
         &slow);
  TryToName(key, &if_index, &var_index, &if_unique_name, &var_unique, &slow,
            &if_notunique);

  BIND(&if_index);
  {
    Comment("integer index");
    Goto(&slow);  // TODO(jkummerow): Implement more smarts here.
  }

  BIND(&if_unique_name);
  {
    Comment("key is unique name");
    Node* unique = var_unique.value();
    CheckForAssociatedProtector(unique, &slow);

    Label dictionary(this), dont_delete(this);
    GotoIf(IsDictionaryMap(receiver_map), &dictionary);

    // Fast properties need to clear recorded slots, which can only be done
    // in C++.
    Goto(&slow);

    BIND(&dictionary);
    {
      Node* properties = LoadProperties(receiver);
      DeleteDictionaryProperty(receiver, properties, unique, context,
                               &dont_delete, &if_notfound);
    }

    BIND(&dont_delete);
    {
      STATIC_ASSERT(LANGUAGE_END == 2);
      GotoIf(SmiNotEqual(language_mode, SmiConstant(SLOPPY)), &slow);
      Return(FalseConstant());
    }
  }

  BIND(&if_notunique);
  {
    // If the string was not found in the string table, then no object can
    // have a property with that name.
    TryInternalizeString(key, &if_index, &var_index, &if_unique_name,
                         &var_unique, &if_notfound, &slow);
  }

  BIND(&if_notfound);
  Return(TrueConstant());

  BIND(&slow);
  {
    TailCallRuntime(Runtime::kDeleteProperty, context, receiver, key,
                    language_mode);
  }
}

}  // namespace internal
}  // namespace v8
