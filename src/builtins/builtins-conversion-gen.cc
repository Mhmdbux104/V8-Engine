// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/builtins/builtins.h"
#include "src/codegen/code-factory.h"
#include "src/codegen/code-stub-assembler.h"
#include "src/objects/objects-inl.h"
#include "src/objects/oddball.h"

namespace v8 {
namespace internal {

// ES6 section 7.1.3 ToNumber ( argument )
TF_BUILTIN(ToNumber, CodeStubAssembler) {
  // TODO(solanes, v8:6949): Changing this to a TNode<Context> crashes with the
  // empty context. Context might not be needed, but it is propagated all over
  // the place and hard to pull out.
  Node* context = Parameter(Descriptor::kContext);
  TNode<Object> input = CAST(Parameter(Descriptor::kArgument));

  Return(ToNumber(context, input));
}

// Like ToNumber, but also converts BigInts.
TF_BUILTIN(ToNumberConvertBigInt, CodeStubAssembler) {
  TNode<Context> context = CAST(Parameter(Descriptor::kContext));
  TNode<Object> input = CAST(Parameter(Descriptor::kArgument));

  Return(ToNumber(context, input, BigIntHandling::kConvertToNumber));
}

// ES6 section 7.1.2 ToBoolean ( argument )
// Requires parameter on stack so that it can be used as a continuation from a
// LAZY deopt.
TF_BUILTIN(ToBooleanLazyDeoptContinuation, CodeStubAssembler) {
  TNode<Object> value = CAST(Parameter(Descriptor::kArgument));

  Label return_true(this), return_false(this);
  BranchIfToBooleanIsTrue(value, &return_true, &return_false);

  BIND(&return_true);
  Return(TrueConstant());

  BIND(&return_false);
  Return(FalseConstant());
}

// // ES6 section 7.1.13 ToObject (argument)
// TF_BUILTIN(ToObject, CodeStubAssembler) {
//   Label if_smi(this, Label::kDeferred), if_jsreceiver(this),
//       if_noconstructor(this, Label::kDeferred),
//       if_wrapjs_primitive_wrapper(this);

//   TNode<Context> context = CAST(Parameter(Descriptor::kContext));
//   TNode<Object> object = CAST(Parameter(Descriptor::kArgument));

//   TVARIABLE(IntPtrT, constructor_function_index_var);

//   GotoIf(TaggedIsSmi(object), &if_smi);

//   TNode<Map> map = LoadMap(CAST(object));
//   TNode<Uint16T> instance_type = LoadMapInstanceType(map);
//   GotoIf(IsJSReceiverInstanceType(instance_type), &if_jsreceiver);

//   TNode<IntPtrT> constructor_function_index =
//       LoadMapConstructorFunctionIndex(map);
//   GotoIf(WordEqual(constructor_function_index,
//                    IntPtrConstant(Map::kNoConstructorFunctionIndex)),
//          &if_noconstructor);
//   constructor_function_index_var = constructor_function_index;
//   Goto(&if_wrapjs_primitive_wrapper);

//   BIND(&if_smi);
//   constructor_function_index_var =
//       IntPtrConstant(Context::NUMBER_FUNCTION_INDEX);
//   Goto(&if_wrapjs_primitive_wrapper);

//   BIND(&if_wrapjs_primitive_wrapper);
//   TNode<NativeContext> native_context = LoadNativeContext(context);
//   TNode<JSFunction> constructor = CAST(LoadContextElement(
//       native_context, constructor_function_index_var.value()));
//   TNode<Map> initial_map = LoadObjectField<Map>(
//       constructor, JSFunction::kPrototypeOrInitialMapOffset);
//   TNode<HeapObject> js_primitive_wrapper =
//       Allocate(JSPrimitiveWrapper::kHeaderSize);
//   StoreMapNoWriteBarrier(js_primitive_wrapper, initial_map);
//   StoreObjectFieldRoot(js_primitive_wrapper,
//                        JSPrimitiveWrapper::kPropertiesOrHashOffset,
//                        RootIndex::kEmptyFixedArray);
//   StoreObjectFieldRoot(js_primitive_wrapper,
//                        JSPrimitiveWrapper::kElementsOffset,
//                        RootIndex::kEmptyFixedArray);
//   StoreObjectField(js_primitive_wrapper, JSPrimitiveWrapper::kValueOffset,
//                    object);
//   Return(js_primitive_wrapper);

//   BIND(&if_noconstructor);
//   ThrowTypeError(context, MessageTemplate::kUndefinedOrNullToObject,
//                  "ToObject");

//   BIND(&if_jsreceiver);
//   Return(object);
// }

// ES6 section 12.5.5 typeof operator
TF_BUILTIN(Typeof, CodeStubAssembler) {
  TNode<Object> object = CAST(Parameter(Descriptor::kObject));

  Return(Typeof(object));
}

}  // namespace internal
}  // namespace v8
