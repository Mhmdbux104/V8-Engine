// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CODEGEN_TURBOSHAFT_BUILTIN_ASSEMBLER_H_
#define V8_CODEGEN_TURBOSHAFT_BUILTIN_ASSEMBLER_H_

#include "src/codegen/heap-object-list.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/define-assembler-macros.inc"
#include "src/compiler/turboshaft/index.h"
#include "src/objects/dictionary.h"
#include "src/objects/swiss-name-dictionary.h"

namespace v8::internal::compiler::turboshaft {

template <template <typename> typename... Reducers>
class TurboshaftBuiltinAssembler : public TSAssembler<Reducers...> {
 public:
  using base = TSAssembler<Reducers...>;
  using ReducerList = typename base::ReducerList;
  Assembler<ReducerList>& Asm() {
    return *static_cast<Assembler<ReducerList>*>(this);
  }

  TurboshaftBuiltinAssembler(PipelineData* data, Isolate* isolate, Graph& graph,
                             Zone* zone)
      : base(data, graph, graph, zone), isolate_(isolate) {}

  // TODO(nicohartmann): Could move the following into the assembler.
  template <typename BitField>
  V<Word32> DecodeWord32(V<Word32> word32) {
    return DecodeWord32(word32, BitField::kShift, BitField::kMask);
  }

  V<Word32> DecodeWord32(V<Word32> word32, uint32_t shift, uint32_t mask) {
    DCHECK_EQ((mask >> shift) << shift, mask);
    if ((std::numeric_limits<uint32_t>::max() >> shift) ==
        ((std::numeric_limits<uint32_t>::max() & mask) >> shift)) {
      return __ Word32ShiftRightLogical(word32, shift);
    } else {
      return __ Word32BitwiseAnd(__ Word32ShiftRightLogical(word32, shift),
                                 (mask >> shift));
    }
  }

#if 0
  V<Boolean> TrueConstant();
  V<Boolean> FalseConstant();
#endif

  Isolate* isolate() { return isolate_; }

 private:
  Isolate* isolate_;
};

}  // namespace v8::internal::compiler::turboshaft

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

#endif  // V8_CODEGEN_TURBOSHAFT_BUILTIN_ASSEMBLER_H_
