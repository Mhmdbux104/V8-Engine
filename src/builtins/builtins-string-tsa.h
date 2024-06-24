// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_STRING_TSA_H_
#define V8_BUILTINS_BUILTINS_STRING_TSA_H_

#include "src/codegen/turboshaft-builtin-assembler.h"
#include "src/common/globals.h"
#include "src/compiler/js-operator.h"
#include "src/compiler/turboshaft/machine-lowering-reducer-inl.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/write-barrier-kind.h"
#include "src/handles/handles-inl.h"
#include "src/objects/casting.h"
#include "src/objects/js-generator.h"
#include "src/objects/string-inl.h"
#include "src/objects/string.h"
#include "src/roots/roots.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"
// #ifdef V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS

template <typename Next>
class StringBuiltinsReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(StringBuiltins)

#if 0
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
#endif

 private:
  Isolate* isolate_ = __ data() -> isolate();
  JSHeapBroker* broker_ = __ data() -> broker();
};

#if 0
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
#endif

class StringBuiltinsAssemblerTS
    : public TSAssembler<StringBuiltinsReducer, MachineLoweringReducer,
                         VariableReducer> {
 public:
  using TSAssembler::TSAssembler;
};

// #endif

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_BUILTINS_BUILTINS_STRING_TSA_H_
