// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_STRING_TSA_H_
#define V8_BUILTINS_BUILTINS_STRING_TSA_H_

#include "src/codegen/turboshaft-builtin-assembler.h"
#include "src/common/globals.h"
#include "src/compiler/js-operator.h"
#include "src/compiler/turboshaft/define-assembler-macros.inc"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/write-barrier-kind.h"
#include "src/objects/casting.h"
#include "src/objects/js-generator.h"
#include "src/objects/string.h"
#include "src/roots/roots.h"
#include "src/handles/handles-inl.h"
#include "src/objects/string-inl.h"

namespace v8::internal::compiler::turboshaft {

// #ifdef V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS

template<typename Next>
class StringBuiltinsReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(StringBuiltins)

    V<Word32> StringCharCodeAt(V<String> string, V<WordPtr> pos) {
      Label<Word32> done(this);

      if (const ConstantOp* cst =
              __ matcher().template TryCast<ConstantOp>(string);
          cst && cst->kind == ConstantOp::Kind::kHeapObject) {
        // For constant SeqString, we have a fast-path that doesn't run through
        // the loop. It requires fewer loads (we only load the map once, but not
        // the instance type), uses static 1/2-byte, and only uses a single
        // comparison to check that the string has indeed the correct SeqString
        // map.
        UnparkedScopeIfNeeded unpark(broker_);
        HeapObjectRef ref = MakeRef(broker_, cst->handle());
        if (ref.IsString()) {
          StringRef str = ref.AsString();
          if (str.IsSeqString()) {
            V<Map> dynamic_map = __ LoadMapField(string);
            Handle<Map> expected_map = str.map(broker_).object();
            IF (__ TaggedEqual(dynamic_map, __ HeapConstant(expected_map))) {
              bool one_byte = str.IsOneByteRepresentation();
              GOTO(done,
                   LoadFromSeqString(string, pos, __ Word32Constant(one_byte)));
            }
          }
        }
      }

      // TODO(dmercadier): the runtime label should be deferred, and because
      // Labels/Blocks don't have deferred annotation, we achieve this by
      // marking all branches to this Label as UNLIKELY, but 1) it's easy to
      // forget one, and 2) it makes the code less clear: `if(x) {} else
      // if(likely(y)) {} else {}` looks like `y` is more likely than `x`, but
      // it just means that `y` is more likely than `!y`.
      Label<> runtime(this);
      // We need a loop here to properly deal with indirect strings
      // (SlicedString, ConsString and ThinString).
      LoopLabel<> loop(this);
      ScopedVar<String> receiver(this, string);
      ScopedVar<WordPtr> position(this, pos);
      GOTO(loop);

      BIND_LOOP(loop) {
        V<Map> map = __ LoadMapField(receiver);
        V<Word32> instance_type = __ LoadInstanceTypeField(map);
        V<Word32> representation =
            __ Word32BitwiseAnd(instance_type, kStringRepresentationMask);

        IF (__ Int32LessThanOrEqual(representation, kConsStringTag)) {
          {
            // if_lessthanoreq_cons
            IF (__ Word32Equal(representation, kConsStringTag)) {
              // if_consstring
              V<String> second = __ template LoadField<String>(
                  receiver, AccessBuilder::ForConsStringSecond());
              GOTO_IF_NOT(
                  LIKELY(__ TaggedEqual(
                      second, __ EmptyStringConstant())),
//                      __ HeapConstant(factory_->empty_string()))),
                  runtime);
              receiver = __ template LoadField<String>(
                  receiver, AccessBuilder::ForConsStringFirst());
              GOTO(loop);
            } ELSE {
              // if_seqstring
              V<Word32> onebyte = __ Word32Equal(
                  __ Word32BitwiseAnd(instance_type, kStringEncodingMask),
                  kOneByteStringTag);
              GOTO(done, LoadFromSeqString(receiver, position, onebyte));
            }
          }
        } ELSE {
          // if_greaterthan_cons
          {
            IF (__ Word32Equal(representation, kThinStringTag)) {
              // if_thinstring
              receiver = __ template LoadField<String>(
                  receiver, AccessBuilder::ForThinStringActual());
              GOTO(loop);
            } ELSE IF (__ Word32Equal(representation, kExternalStringTag)) {
              // if_externalstring
              // We need to bailout to the runtime for uncached external
              // strings.
              GOTO_IF(UNLIKELY(__ Word32Equal(
                          __ Word32BitwiseAnd(instance_type,
                                              kUncachedExternalStringMask),
                          kUncachedExternalStringTag)),
                      runtime);

              OpIndex data = __ LoadField(
                  receiver, AccessBuilder::ForExternalStringResourceData());
              IF (__ Word32Equal(
                      __ Word32BitwiseAnd(instance_type, kStringEncodingMask),
                      kTwoByteStringTag)) {
                // if_twobyte
                constexpr uint8_t twobyte_size_log2 = 1;
                V<Word32> value = __ Load(
                    data, position,
                    LoadOp::Kind::Aligned(BaseTaggedness::kUntaggedBase),
                    MemoryRepresentation::Uint16(), 0, twobyte_size_log2);
                GOTO(done, value);
              } ELSE {
                // if_onebyte
                constexpr uint8_t onebyte_size_log2 = 0;
                V<Word32> value = __ Load(
                    data, position,
                    LoadOp::Kind::Aligned(BaseTaggedness::kUntaggedBase),
                    MemoryRepresentation::Uint8(), 0, onebyte_size_log2);
                GOTO(done, value);
              }
            } ELSE IF (LIKELY(
                          __ Word32Equal(representation, kSlicedStringTag))) {
              // if_slicedstring
              V<Smi> offset = __ template LoadField<Smi>(
                  receiver, AccessBuilder::ForSlicedStringOffset());
              receiver = __ template LoadField<String>(
                  receiver, AccessBuilder::ForSlicedStringParent());
              position = __ WordPtrAdd(
                  position, __ ChangeInt32ToIntPtr(__ UntagSmi(offset)));
              GOTO(loop);
            } ELSE {
              GOTO(runtime);
            }
          }
        }

        if (BIND(runtime)) {
          V<Word32> value =
              __ UntagSmi(V<Smi>::Cast(__ CallRuntime_StringCharCodeAt(
                  __ data()->isolate(), __ NoContextConstant(), receiver,
                  __ TagSmi(__ TruncateWordPtrToWord32(position)))));
          GOTO(done, value);
        }
      }

      BIND(done, result);
      return result;
    }

  // Loads a surrogate pair from {string} starting at {index} and returns the
  // result encode in {encoding}. Note that UTF32 encoding is identical to the
  // code point. If the string's {length} is already available, it can be passed, otherwise it will be loaded when required.
  V<Word32> LoadSurrogatePairAt(V<String> string, OptionalV<WordPtr> length,
                                V<WordPtr> index, UnicodeEncoding encoding) {
    Label<Word32> done(this);

    V<Word32> first_code_unit = __ StringCharCodeAt(string, index);
    GOTO_IF_NOT(UNLIKELY(__ Word32Equal(
                    __ Word32BitwiseAnd(first_code_unit, 0xFC00), 0xD800)),
                done, first_code_unit);
    if(!length.has_value()) {
        length = __ ChangeUint32ToUintPtr(__ template LoadField<Word32>(
            string, AccessBuilder::ForStringLength()));
    }
    V<WordPtr> next_index = __ WordPtrAdd(index, 1);
    GOTO_IF_NOT(__ IntPtrLessThan(next_index, length.value()), done, first_code_unit);

    V<Word32> second_code_unit = __ StringCharCodeAt(string, next_index);
    GOTO_IF_NOT(
        __ Word32Equal(__ Word32BitwiseAnd(second_code_unit, 0xFC00), 0xDC00),
        done, first_code_unit);

    switch (encoding) {
      case UnicodeEncoding::UTF16: {
// Need to swap the order for big-endian platforms
#if V8_TARGET_BIG_ENDIAN
        V<Word32> value = __ Word32BitwiseOr(
            __ Word32ShiftLeft(first_code_unit, 16), second_code_unit);
#else
        V<Word32> value = __ Word32BitwiseOr(
            __ Word32ShiftLeft(second_code_unit, 16), first_code_unit);
#endif
        GOTO(done, value);
        break;
      }
      case UnicodeEncoding::UTF32: {
        const int32_t surrogate_offset = 0x10000 - (0xD800 << 10) - 0xDC00;
        V<Word32> value =
            __ Word32Add(__ Word32ShiftLeft(first_code_unit, 10),
                         __ Word32Add(second_code_unit, surrogate_offset));
        GOTO(done, value);
        break;
      }
    }

    BIND(done, result);
    return result;
  }

    V<String> StringFromSingleCodePoint(V<Word32> codepoint,
        UnicodeEncoding encoding) {
        Label<String> done(this);
        // Check if the input is a single code unit.
        GOTO_IF(LIKELY(__ Uint32LessThan(codepoint, 0x10000)),
                  done, StringFromSingleCharCode(codepoint));
        
        V<Word32> code;
        switch(encoding) {
            case UnicodeEncoding::UTF16:
                code = codepoint;
                break;
            case UnicodeEncoding::UTF32: {
            // Convert UTF32 to UTF16 code units and store as a 32 bit word.
            V<Word32> lead_offset = __ Word32Constant(0xD800 - (0x10000 >> 10));

            // lead = (codepoint >> 10) + LEAD_OFFSET
            V<Word32> lead = __ Word32Add(
                __ Word32ShiftRightLogical(codepoint, 10), lead_offset);

            // trail = (codepoint & 0x3FF) + 0xDC00
            V<Word32> trail =
                __ Word32Add(__ Word32BitwiseAnd(codepoint, 0x3FF), 0xDC00);

            // codepoint = (trail << 16) | lead
#if V8_TARGET_BIG_ENDIAN
            code = __ Word32BitwiseOr(__ Word32ShiftLeft(lead, 16), trail);
#else
            code = __ Word32BitwiseOr(__ Word32ShiftLeft(trail, 16), lead);
#endif
            break;
            }
        }

        Uninitialized<SeqTwoByteString> string = AllocateSeqTwoByteString(2, AllocationType::kYoung);
#if 0
        // Write the code as a single 32-bit value by adapting the elements
        // access to SeqTwoByteString characters.
        ElementAccess char_access =
            AccessBuilder::ForSeqTwoByteStringCharacter();
        char_access.machine_type = MachineType::Uint32();
        __ InitializeNonArrayBufferElement(string, char_access,
                                           __ IntPtrConstant(0), code);
#endif
        // Write the code as a single 32-bit value by adapting the elements
        // access to SeqTwoByteString characters.
        auto access = AccessBuilderTS::ForSeqTwoByteStringCharacter();
        access.machine_type = MachineType::Uint32();
        __ InitializeElement(string, access, 0, code);
        GOTO(done, __ FinishInitialization(std::move(string)));

        BIND(done, result);
        return result;
    }

    V<String> StringFromSingleCharCode(V<Word32> code) {
        Label<String> done(this);

        // Check if the {code} is a one byte character.
        IF (LIKELY(__ Uint32LessThanOrEqual(code,
                                            String::kMaxOneByteCharCode))) {
          // Load the isolate wide single character string table.
          V<FixedArray> table = SingleCharacterStringTableConstant();

          // Compute the {table} index for {code}.
          V<WordPtr> index = __ ChangeUint32ToUintPtr(code);

          // Load the string for the {code} from the single character string
          // table.
          V<String> entry = __ template LoadElement(table,
            AccessBuilderTS::ForFixedArrayElement<String>(), index);

          // Use the {entry} from the {table}.
          GOTO(done, entry);
        } ELSE {
            Uninitialized<SeqTwoByteString> string = AllocateSeqTwoByteString(1, AllocationType::kYoung);
         __ InitializeElement(string, AccessBuilderTS::ForSeqTwoByteStringCharacter(),
                0, code);
          GOTO(done, __ FinishInitialization(std::move(string)));
        }

        BIND(done, result);
        return result;
    }

    Uninitialized<SeqTwoByteString> AllocateSeqTwoByteString(uint32_t length, AllocationType type) {
        // FIXME: Comment("AllocateSeqTwoByteString");
        DCHECK_GT(length, 0);
        // Allocate a new string object.
        Uninitialized<SeqTwoByteString> string = __ template Allocate<SeqTwoByteString>(SeqTwoByteString::SizeFor(length),
            type);
        // Set padding to 0.
        __ Initialize(string, __ IntPtrConstant(0), MemoryRepresentation::TaggedSigned(),
            WriteBarrierKind::kNoWriteBarrier, SeqTwoByteString::SizeFor(length) - kObjectAlignment);
        // Initialize remaining fields.
        DCHECK(RootsTable::IsImmortalImmovable(RootIndex::kSeqTwoByteStringMap));
        __ InitializeField(string, AccessBuilderTS::ForMap(), LoadRoot(RootIndex::kSeqTwoByteStringMap));
        __ InitializeField(string, AccessBuilderTS::ForStringLength(), length);
        __ InitializeField(string, AccessBuilderTS::ForNameRawHashField(), Name::kEmptyHashField);
        // Do not finish allocation here, because the caller has to initialize characters.
        return string;        
    }

    V<Object> LoadRoot(RootIndex root_index) {
        Isolate* isolate = __ data()->isolate();
        DCHECK_NOT_NULL(isolate);
        if(RootsTable::IsImmortalImmovable(root_index)) {
            Tagged<Object> root = isolate->root(root_index);
            if(IsSmi(root)) {
                return __ SmiConstant(Cast<Smi>(root));
            } else {
                return HeapConstantMaybeHole(Handle<HeapObject>(Cast<HeapObject>(root), isolate));
            }
        }

        // TODO(jgruber): In theory we could generate better code for this by
        // letting the macro assembler decide how to load from the roots list. In most
        // cases, it would boil down to loading from a fixed kRootRegister offset.
        OpIndex isolate_root =
            __ ExternalConstant(ExternalReference::isolate_root(isolate));
        int offset = IsolateData::root_slot_offset(root_index);
        return __ LoadOffHeap(isolate_root, offset, MemoryRepresentation::AnyTagged());
    }

    // TODO(nicohartmann): Move the following stuff to a more generic reducer.
    V<HeapObject> HeapConstantMaybeHole(Handle<HeapObject> value) {
        return __ HeapConstant(value);
    }

    V<HeapObject> HeapConstantNoHole(Handle<HeapObject> value) {
        CHECK(!IsAnyHole(*value));
        return __ HeapConstant(value);
    }

    V<HeapObject> HeapConstantHole(Handle<HeapObject> value) {
        DCHECK(IsAnyHole(*value));
        return __ HeapConstant(value);
    }

#define HEAP_CONSTANT_ACCESSOR(rootIndexName, rootAccessorName, name) \
    V<RemoveTagged<decltype(std::declval<ReadOnlyRoots>().rootAccessorName())>::type> \
    name##Constant() { \
        return V<RemoveTagged<decltype(std::declval<ReadOnlyRoots>().rootAccessorName())>::type>::Cast( \
        LoadRoot(RootIndex::k##rootIndexName)); \
    }
    HEAP_IMMUTABLE_IMMOVABLE_OBJECT_LIST(HEAP_CONSTANT_ACCESSOR)
#undef HEAP_CONSTANT_ACCESSOR

private:
    Isolate* isolate_ = __ data()->isolate();
    JSHeapBroker* broker_ = __ data()->broker();
};

class StringBuiltinsAssemblerTS : public TurboshaftBuiltinAssembler<StringBuiltinsReducer> {
 public:
  using TurboshaftBuiltinAssembler::TurboshaftBuiltinAssembler;

  V<Word32> LoadStringLengthAsWord32(V<String> string) {
    return __ LoadField(string, AccessBuilderTS::ForStringLength());
  }

  V<WordPtr> LoadStringLengthAsWord(V<String> string) {
    return __ ChangeInt32ToIntPtr(LoadStringLengthAsWord32(string));
  }
};

// #endif

}  // namespace v8::internal::compiler::turboshaft

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

#endif  // V8_BUILTINS_BUILTINS_STRING_TSA_H_
