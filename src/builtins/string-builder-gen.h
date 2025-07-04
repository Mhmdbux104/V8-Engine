// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_STRING_BUILDER_GEN_H_
#define V8_BUILTINS_STRING_BUILDER_GEN_H_

#include "src/codegen/code-stub-assembler.h"
#include "src/objects/string.h"

namespace v8::internal {

class StringBuilderAssembler : public CodeStubAssembler {
 public:
  explicit StringBuilderAssembler(compiler::CodeAssemblerState* state,
                                  TNode<ContextOrEmptyContext> context);

  void Append(TNode<String> string, TNode<Uint32T> length);
  void Append_NonEmpty(TNode<String> string, TNode<Uint32T> length);

  TNode<String> ToString();

  VariableList merge_vars(Zone* zone) {
    return VariableList({&var_builder_, &var_map_, &var_length_}, zone);
  }

 private:
  TNode<ContextOrEmptyContext> context_;
  TVariable<String> var_builder_;
  TVariable<Map> var_map_;
  TVariable<Uint32T> var_length_;
};

}  // namespace v8::internal

#endif  // V8_BUILTINS_STRING_BUILDER_GEN_H_
