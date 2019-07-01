// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_DYNAMIC_CCALL_GEN_H_
#define V8_BUILTINS_BUILTINS_DYNAMIC_CCALL_GEN_H_

#include "src/codegen/code-stub-assembler.h"

namespace v8 {
namespace internal {

class DynamicCCallBuiltinsAssembler : public CodeStubAssembler {
 private:
  TNode<RawPtrT> LoadDynamicFunction(int index);
  TNode<RawPtrT> LoadScriptWrappable(TNode<HeapObject> object);

  template <typename T>
  struct ConvertArgs {
    static T Get(DynamicCCallBuiltinsAssembler*, T arg) { return arg; }
  };

  template <>
  struct ConvertArgs<TNode<HeapObject>> {
    static TNode<RawPtrT> Get(DynamicCCallBuiltinsAssembler* assembler,
                              TNode<HeapObject> arg) {
      return assembler->LoadScriptWrappable(arg);
    }
  };

  friend struct ConvertArgs<TNode<HeapObject>>;

#define FOREACH_TNODE_MACHINE_TYPE_MAPPING(V) \
  V(RawPtrT, MachineType::Pointer())          \
  V(Uint32T, MachineType::Uint32())           \
  V(UintPtrT, MachineType::UintPtr())

#define DECLARE_MACHINE_TYPE_PAIR(tNode, mType)                                \
  std::pair<MachineType, TNode<tNode>> MakeMachineTypePair(TNode<tNode> arg) { \
    return std::make_pair(mType, arg);                                         \
  }
  FOREACH_TNODE_MACHINE_TYPE_MAPPING(DECLARE_MACHINE_TYPE_PAIR)
#undef DECLARE_MACHINE_TYPE_PAIR

#undef FOREACH_TNODE_MACHINE_TYPE_MAPPING

  template <typename... TArgs>
  void DynamicCCallImpl(TNode<RawPtrT> function, TArgs... args) {
    CallCFunction(function, MachineType::Pointer(),
                  MakeMachineTypePair(args)...);
  }

 public:
  explicit DynamicCCallBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

  void SetDynamicFunctionTable(TNode<UintPtrT> function_table);

  template <typename... TArgs>
  void DynamicCCall(int index, TArgs... args) {
    return DynamicCCallImpl(LoadDynamicFunction(index),
                            ConvertArgs<TArgs>::Get(this, args)...);
  }
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_DYNAMIC_CCALL_GEN_H_
