// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_SIMPLIFIED_OPTIMIZATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_SIMPLIFIED_OPTIMIZATION_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/opmasks.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <class Next>
class SimplifiedOptimizationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(SimplifiedOptimization)

  std::optional<V<Word32>> TryGetStaticStringEncoding(V<String> string) {
    const ConstantOp* constant =
        __ Get(string).template TryCast<Opmask::kHeapConstant>();
    if (!constant) return {};

    UnparkedScopeIfNeeded unpark(broker_);
    HeapObjectRef ref = MakeRef(broker_, constant->handle());
    CHECK(ref.IsString());

    if (ref.AsString().IsOneByteRepresentation()) {
      return __ Word32Constant(kOneByteStringTag);
    } else {
      return __ Word32Constant(kTwoByteStringTag);
    }
  }

  V<Word32> REDUCE(StringEncoding)(V<String> string) {
    if (ShouldSkipOptimizationStep()) {
      return Next::ReduceStringEncoding(string);
    }

    if (const NewConsStringOp* cons_string =
            __ Get(string).template TryCast<NewConsStringOp>()) {
      return cons_string->encoding();
    }

    if (std::optional<V<Word32>> maybe_static_encoding =
            TryGetStaticStringEncoding(string)) {
      return *maybe_static_encoding;
    }

    return Next::ReduceStringEncoding(string);
  }

 private:
  JSHeapBroker* broker_ = __ data() -> broker();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_SIMPLIFIED_OPTIMIZATION_REDUCER_H_
