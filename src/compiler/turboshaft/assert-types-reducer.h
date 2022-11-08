// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_ASSERT_TYPES_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_ASSERT_TYPES_REDUCER_H_

#include "src/base/vector.h"
#include "src/codegen/callable.h"
#include "src/compiler/common-operator.h"
#include "src/compiler/frame.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/types.h"
#include "src/objects/turboshaft-types-inl.h"

namespace v8::internal::compiler::turboshaft {

template <class Next>
class AssertTypesReducer : public Next {
 public:
  using Next::Asm;
  AssertTypesReducer()
      : graph_(&Asm().input_graph()),
        types_(Asm().input_graph().operation_types()) {}

  uint32_t NoContextConstant() { return IntToSmi(Context::kNoContext); }

  OpIndex ReduceConstant(ConstantOp::Kind kind, ConstantOp::Storage value) {
    OpIndex index = Next::ReduceConstant(kind, value);
    if (!index.valid()) return index;
    if (emitting_asserts_) return index;

    const Type& type = types_[index];
    if (type.IsInvalid()) return index;

    if (kind == ConstantOp::Kind::kWord32) {
      DCHECK_EQ(emitting_asserts_, false);
      DCHECK(type.Is(Type::Word32()));
      emitting_asserts_ = true;
      Callable const callable = Builtins::CallableFor(
          Asm().isolate(), Builtin::kCheckTurboshaftWord32Type);
      //        Builtin::kCheckTurboshaftType);
      const CallDescriptor* call_descriptor = Linkage::GetStubCallDescriptor(
          graph_->graph_zone(), callable.descriptor(),
          callable.descriptor().GetStackParameterCount(),
          CallDescriptor::kNoFlags, Operator::kNoThrow | Operator::kNoDeopt);

      base::SmallVector<OpIndex, 16> arguments;
      arguments.push_back(index);
      //      arguments.push_back(Asm().Word32Constant(0));
      Handle<TurboshaftType> expected_type =
          type.AllocateOnHeap(Asm().isolate()->factory());
      arguments.push_back(
          Asm().HeapConstant(Handle<TurboshaftWordType>::cast(expected_type)));
      //      ConstWordRangeType<32> range(type.payload());
      //      arguments.push_back(Asm().Word32Constant(range.from()- 1));
      //      arguments.push_back(Asm().Word32Constant(range.to()));
      arguments.push_back(
          Asm().Word32Constant(static_cast<uint32_t>(IntToSmi(index.id()))));
      arguments.push_back(Asm().Word32Constant(NoContextConstant()));
      OpIndex callee = Asm().HeapConstant(callable.code());
      Asm().Call(callee, {arguments.data(), arguments.size()}, call_descriptor);
      emitting_asserts_ = false;
    }
    return index;
  }

 private:
  const Graph* graph_;
  const GrowingSidetable<Type>& types_;
  bool emitting_asserts_ = false;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_ASSERT_TYPES_REDUCER_H_
