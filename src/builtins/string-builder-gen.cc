// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/string-builder-gen.h"

#include "src/builtins/builtins-string-gen.h"

namespace v8::internal {

#include "src/codegen/define-code-stub-assembler-macros.inc"

StringBuilderAssembler::StringBuilderAssembler(
    compiler::CodeAssemblerState* state, TNode<ContextOrEmptyContext> context)
    : CodeStubAssembler(state),
      context_(context),
      var_builder_(EmptyStringConstant(), this),
      var_map_(LoadMap(var_builder_.value()), this),
      var_length_(Uint32Constant(0), this) {}

void StringBuilderAssembler::Append(TNode<String> string,
                                    TNode<Uint32T> length) {
  CSA_DCHECK(this, Word32Equal(length, LoadStringLengthAsWord32(string)));
  Label out(this);
  GotoIf(Word32Equal(length, Uint32Constant(0)), &out, GotoHint::kFallthrough);
  Append_NonEmpty(string, length);
  Goto(&out);
  BIND(&out);
}

void StringBuilderAssembler::Append_NonEmpty(TNode<String> string,
                                             TNode<Uint32T> length) {
  StringBuiltinsAssembler sbasm(state());
  Label runtime(this, Label::kDeferred), non_cons(this), out(this);
  CSA_DCHECK(this, Word32Equal(length, LoadStringLengthAsWord32(string)));
  auto new_length = Uint32Add(var_length_.value(), length);
  string = sbasm.UnpackIfThin(string);

  // If new length is greater than String::kMaxLength, goto runtime to
  // throw. Note: we also need to invalidate the string length protector, so
  // can't just throw here directly.
  GotoIf(Uint32GreaterThan(new_length, Uint32Constant(String::kMaxLength)),
         &runtime, GotoHint::kFallthrough);

  GotoIf(Uint32LessThan(new_length, Uint32Constant(ConsString::kMinLength)),
         &non_cons);

  // Build a new ConsString.
  {
    CSA_DCHECK(this,
               Word32BinaryNot(IsThinStringMap(LoadMap(var_builder_.value()))));
    CSA_DCHECK(this, Word32BinaryNot(IsThinStringMap(LoadMap(string))));
    Label one_byte(this), two_byte(this);

    Branch(sbasm.AreBothOneByteStringMaps(var_map_.value(), LoadMap(string)),
           &one_byte, &two_byte, BranchHint::kTrue);

    BIND(&one_byte);
    var_builder_ =
        sbasm.AllocateConsString(ConsOneByteStringMapConstant(), new_length,
                                 var_builder_.value(), string);
    Goto(&out);

    BIND(&two_byte);
    auto map = ConsTwoByteStringMapConstant();
    var_builder_ =
        sbasm.AllocateConsString(map, new_length, var_builder_.value(), string);
    var_map_ = map;
    Goto(&out);
  }

  BIND(&non_cons);
  {
    var_builder_ = sbasm.StringAdd_ToSequential(
        context_, new_length, var_builder_.value(), var_length_.value(), string,
        length, &runtime);
    Goto(&out);
  }

  BIND(&runtime);
  {
    var_builder_ = CAST(CallRuntime(Runtime::kStringAdd, context_,
                                    var_builder_.value(), string));
    var_map_ = LoadMap(var_builder_.value());
    Goto(&out);
  }

  BIND(&out);
  var_length_ = new_length;
}

TNode<String> StringBuilderAssembler::ToString() {
  return var_builder_.value();
}

#include "src/codegen/undef-code-stub-assembler-macros.inc"

}  // namespace v8::internal
