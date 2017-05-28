// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-constructor-gen.h"
#include "src/builtins/builtins-iterator-gen.h"
#include "src/builtins/builtins-utils-gen.h"
#include "src/code-stub-assembler.h"
#include "src/objects/hash-table.h"

namespace v8 {
namespace internal {

using compiler::Node;

template <typename CollectionType>
class CollectionsBuiltinsAssembler : public CodeStubAssembler {
 public:
  explicit CollectionsBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

 protected:
  Node* AllocateJSMap(Node* js_map_function);

  Node* EntryToIndex(Node* entry, Node* num_buckets);
  Node* HashToEntry(Node* table, Node* hash, Node* num_buckets);

  Node* GetBucketCount(Node* table);
  Node* GetExistingHash(Node* context, Node* key);

  Node* GetKey(Node* table, Node* entry, Node* num_buckets);
  Node* GetNext(Node* table, Node* entry, Node* num_buckets);
  Node* GetValue(Node* table, Node* entry, Node* num_buckets);

  Node* FindEntry(Node* table, Node* num_buckets, Node* key, Node* hash);

 private:
  Node* IsNaN(Node* key);
};

class MapBuiltinsAssembler
    : public CollectionsBuiltinsAssembler<OrderedHashMap> {
 public:
  explicit MapBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CollectionsBuiltinsAssembler(state) {}
};

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::GetBucketCount(
    Node* table) {
  CSA_ASSERT(this, WordEqual(LoadMap(table), OrderedHashTableMapConstant()));

  Node* const kNumberOfBucketsIndex =
      IntPtrConstant(CollectionType::kNumberOfBucketsIndex);

  return LoadFixedArrayElement(table, kNumberOfBucketsIndex);
}

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::EntryToIndex(
    Node* entry, Node* num_buckets) {
  CSA_ASSERT(this, TaggedIsPositiveSmi(entry));
  CSA_ASSERT(this, TaggedIsSmi(num_buckets));

  Node* const hash_table_start_index =
      SmiConstant(CollectionType::kHashTableStartIndex);
  Node* const data_table_start_index =
      SmiAdd(hash_table_start_index, num_buckets);

  Node* const entry_size = SmiConstant(CollectionType::kEntrySize);
  Node* const data_table_entry_index = SmiMul(entry, entry_size);
  Node* const entry_index =
      SmiAdd(data_table_start_index, data_table_entry_index);

  return entry_index;
}

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::HashToEntry(
    Node* table, Node* hash, Node* num_buckets) {
  CSA_ASSERT(this, TaggedIsSmi(hash));
  CSA_ASSERT(this, TaggedIsSmi(num_buckets));
  CSA_ASSERT(this, WordEqual(LoadMap(table), OrderedHashTableMapConstant()));

  Node* const bucket = SmiAnd(hash, SmiSub(num_buckets, SmiConstant(1)));

  Node* const index =
      SmiAdd(SmiConstant(CollectionType::kHashTableStartIndex), bucket);
  CSA_ASSERT(this, SmiLessThan(index, LoadFixedArrayBaseLength(table)));

  const ParameterMode mode = SMI_PARAMETERS;
  Node* const entry = LoadFixedArrayElement(table, index, 0, mode);
  CSA_ASSERT(this, TaggedIsSmi(entry));

  return entry;
}

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::GetKey(Node* table,
                                                           Node* entry,
                                                           Node* num_buckets) {
  CSA_ASSERT(this, TaggedIsPositiveSmi(entry));
  CSA_ASSERT(this, TaggedIsSmi(num_buckets));
  CSA_ASSERT(this, WordEqual(LoadMap(table), OrderedHashTableMapConstant()));

  Node* const index = EntryToIndex(entry, num_buckets);
  CSA_ASSERT(this, SmiLessThan(index, LoadFixedArrayBaseLength(table)));

  const ParameterMode mode = SMI_PARAMETERS;
  Node* const key = LoadFixedArrayElement(table, index, 0, mode);

  return key;
}

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::GetValue(
    Node* table, Node* entry, Node* num_buckets) {
  CSA_ASSERT(this, TaggedIsPositiveSmi(entry));
  CSA_ASSERT(this, TaggedIsSmi(num_buckets));
  CSA_ASSERT(this, WordEqual(LoadMap(table), OrderedHashTableMapConstant()));

  Node* const index = EntryToIndex(entry, num_buckets);
  CSA_ASSERT(this, SmiLessThan(index, LoadFixedArrayBaseLength(table)));

  const ParameterMode mode = SMI_PARAMETERS;
  Node* const offset = SmiAdd(index, SmiConstant(CollectionType::kValueOffset));
  CSA_ASSERT(this, SmiLessThan(offset, LoadFixedArrayBaseLength(table)));

  Node* const value = LoadFixedArrayElement(table, offset, 0, mode);
  return value;
}

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::GetNext(Node* table,
                                                            Node* entry,
                                                            Node* num_buckets) {
  CSA_ASSERT(this, TaggedIsPositiveSmi(entry));
  CSA_ASSERT(this, TaggedIsSmi(num_buckets));
  CSA_ASSERT(this, WordEqual(LoadMap(table), OrderedHashTableMapConstant()));

  Node* const index = EntryToIndex(entry, num_buckets);
  CSA_ASSERT(this, SmiLessThan(index, LoadFixedArrayBaseLength(table)));

  const ParameterMode mode = SMI_PARAMETERS;
  Node* const offset = SmiAdd(index, SmiConstant(CollectionType::kChainOffset));
  CSA_ASSERT(this, SmiLessThan(offset, LoadFixedArrayBaseLength(table)));

  Node* const next = LoadFixedArrayElement(table, offset, 0, mode);
  CSA_ASSERT(this, TaggedIsSmi(next));

  return next;
}

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::GetExistingHash(
    Node* context, Node* key) {
  VARIABLE(var_hash, MachineRepresentation::kTagged);

  Label if_smi(this), if_name(this), if_jsobject(this), exit(this);
  // TODO(gsathya): Smi should be the fast case with no branches.
  GotoIf(TaggedIsSmi(key), &if_smi);

  Node* const map = LoadMap(key);
  Node* const instance_type = LoadMapInstanceType(map);
  GotoIf(IsNameInstanceType(instance_type), &if_name);
  GotoIf(IsJSObjectInstanceType(instance_type), &if_jsobject);

  Node* const hash = CallRuntime(Runtime::kGenericHash, context, key);
  var_hash.Bind(hash);
  Goto(&exit);

  BIND(&if_smi);
  {
    Node* const seed = Int32Constant(kZeroHashSeed);
    Node* const hash =
        SmiTag(ChangeUint32ToWord(ComputeIntegerHash(SmiUntag(key), seed)));
    var_hash.Bind(hash);
    Goto(&exit);
  }

  BIND(&if_name);
  {
    Node* const hash = CallRuntime(Runtime::kNameGetHash, context, key);
    var_hash.Bind(hash);
    Goto(&exit);
  }

  BIND(&if_jsobject);
  {
    Node* const hash =
        GetProperty(context, key, isolate()->factory()->hash_code_symbol());
    var_hash.Bind(hash);
    Goto(&exit);
  }

  BIND(&exit);
  CSA_ASSERT(this, Word32Or(IsUndefined(var_hash.value()),
                            TaggedIsSmi(var_hash.value())));
  return var_hash.value();
}

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::IsNaN(Node* key) {
  Node* const int_false = Int32Constant(0);
  Node* const int_true = Int32Constant(1);
  VARIABLE(var_result, MachineRepresentation::kWord32, int_false);
  Label exit(this);

  Node* const float_key = TryTaggedToFloat64(key, &exit);
  var_result.Bind(SelectConstant(Float64Equal(float_key, float_key), int_false,
                                 int_true, MachineRepresentation::kWord32));
  Goto(&exit);

  BIND(&exit);
  return var_result.value();
}

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::FindEntry(Node* table,
                                                              Node* num_buckets,
                                                              Node* key,
                                                              Node* hash) {
  CSA_ASSERT(this, TaggedIsSmi(hash));
  CSA_ASSERT(this, TaggedIsSmi(num_buckets));
  CSA_ASSERT(this, WordEqual(LoadMap(table), OrderedHashTableMapConstant()));

  Node* entry = HashToEntry(table, hash, num_buckets);
  CSA_ASSERT(this, TaggedIsSmi(entry));

  VARIABLE(var_entry, MachineRepresentation::kTagged, entry);
  VARIABLE(var_candidate, MachineRepresentation::kTagged, UndefinedConstant());

  Label exit(this);
  GotoIfNot(TaggedIsPositiveSmi(entry), &exit);

  Node* candidate = GetKey(table, entry, num_buckets);
  var_candidate.Bind(candidate);

  Node* const true_boolean = BooleanConstant(true);
  GotoIf(WordEqual(StrictEqual(candidate, key), true_boolean), &exit);

  Node* const key_is_nan = IsNaN(key);

  Variable* loop_vars[] = {&var_entry, &var_candidate};
  Label loop(this, 2, loop_vars);
  Goto(&loop);

  BIND(&loop);
  {
    Node* is_nan = IsNaN(var_candidate.value());
    GotoIf(Word32And(key_is_nan, is_nan), &exit);

    entry = GetNext(table, var_entry.value(), num_buckets);
    CSA_ASSERT(this, TaggedIsSmi(entry));
    var_entry.Bind(entry);

    GotoIfNot(TaggedIsPositiveSmi(entry), &exit);

    candidate = GetKey(table, entry, num_buckets);
    var_candidate.Bind(candidate);

    GotoIf(WordEqual(StrictEqual(candidate, key), true_boolean), &exit);
    Goto(&loop);
  }

  BIND(&exit);
  return var_entry.value();
}

template <typename CollectionType>
Node* CollectionsBuiltinsAssembler<CollectionType>::AllocateJSMap(
    Node* js_map_function) {
  Node* const initial_map = LoadObjectField(
      js_map_function, JSFunction::kPrototypeOrInitialMapOffset);
  Node* const instance = AllocateJSObjectFromMap(initial_map);

  StoreObjectFieldRoot(instance, JSMap::kTableOffset,
                       Heap::kUndefinedValueRootIndex);

  return instance;
}

TF_BUILTIN(MapConstructor, MapBuiltinsAssembler) {
  // TODO(gsathya): Don't use arguments adaptor
  Node* const iterable = Parameter(Descriptor::kIterable);
  Node* const new_target = Parameter(Descriptor::kNewTarget);
  Node* const context = Parameter(Descriptor::kContext);

  Label if_target_is_undefined(this, Label::kDeferred);
  GotoIf(IsUndefined(new_target), &if_target_is_undefined);

  Node* const native_context = LoadNativeContext(context);
  Node* const js_map_fun =
      LoadContextElement(native_context, Context::JS_MAP_FUN_INDEX);

  VARIABLE(var_result, MachineRepresentation::kTagged);

  Label init(this), exit(this), if_targetisnotmodified(this),
      if_targetismodified(this);
  Branch(WordEqual(js_map_fun, new_target), &if_targetisnotmodified,
         &if_targetismodified);

  BIND(&if_targetisnotmodified);
  {
    Node* const instance = AllocateJSMap(js_map_fun);
    var_result.Bind(instance);
    Goto(&init);
  }

  BIND(&if_targetismodified);
  {
    ConstructorBuiltinsAssembler constructor_assembler(this->state());
    Node* const instance = constructor_assembler.EmitFastNewObject(
        context, js_map_fun, new_target);
    var_result.Bind(instance);
    Goto(&init);
  }

  BIND(&init);
  // TODO(gsathya): Remove runtime call once OrderedHashTable is ported.
  CallRuntime(Runtime::kMapInitialize, context, var_result.value());

  GotoIf(Word32Or(IsUndefined(iterable), IsNull(iterable)), &exit);

  Label if_notcallable(this);
  // TODO(gsathya): Add fast path for unmodified maps.
  Node* const adder = GetProperty(context, var_result.value(),
                                  isolate()->factory()->set_string());
  GotoIf(TaggedIsSmi(adder), &if_notcallable);
  GotoIfNot(IsCallable(adder), &if_notcallable);

  IteratorBuiltinsAssembler iterator_assembler(this->state());
  Node* const iterator = iterator_assembler.GetIterator(context, iterable);
  GotoIf(IsUndefined(iterator), &exit);

  Node* const fast_iterator_result_map =
      LoadContextElement(native_context, Context::ITERATOR_RESULT_MAP_INDEX);

  VARIABLE(var_exception, MachineRepresentation::kTagged, UndefinedConstant());

  Label loop(this), if_notobject(this), if_exception(this);
  Goto(&loop);

  BIND(&loop);
  {
    Node* const next = iterator_assembler.IteratorStep(
        context, iterator, &exit, fast_iterator_result_map);

    Node* const next_value = iterator_assembler.IteratorValue(
        context, next, fast_iterator_result_map);

    GotoIf(TaggedIsSmi(next_value), &if_notobject);
    GotoIfNot(IsJSReceiver(next_value), &if_notobject);

    Node* const k =
        GetProperty(context, next_value, isolate()->factory()->zero_string());
    GotoIfException(k, &if_exception, &var_exception);

    Node* const v =
        GetProperty(context, next_value, isolate()->factory()->one_string());
    GotoIfException(v, &if_exception, &var_exception);

    Node* add_call = CallJS(CodeFactory::Call(isolate()), context, adder,
                            var_result.value(), k, v);
    GotoIfException(add_call, &if_exception, &var_exception);
    Goto(&loop);

    BIND(&if_notobject);
    {
      Node* const exception = MakeTypeError(
          MessageTemplate::kIteratorValueNotAnObject, context, next_value);
      var_exception.Bind(exception);
      Goto(&if_exception);
    }
  }

  BIND(&if_exception);
  {
    iterator_assembler.IteratorClose(context, iterator, var_exception.value());
  }

  BIND(&if_notcallable);
  {
    Node* const message_id = SmiConstant(MessageTemplate::kPropertyNotFunction);
    Node* const receiver_str = HeapConstant(isolate()->factory()->set_string());
    CallRuntime(Runtime::kThrowTypeError, context, message_id, adder,
                receiver_str, var_result.value());
    Unreachable();
  }

  BIND(&if_target_is_undefined);
  {
    Node* const message_id =
        SmiConstant(MessageTemplate::kConstructorNotFunction);
    CallRuntime(Runtime::kThrowTypeError, context, message_id, new_target);
    Unreachable();
  }

  BIND(&exit);
  Return(var_result.value());
}

TF_BUILTIN(MapGet, MapBuiltinsAssembler) {
  const int kKeyArg = 0;

  Node* argc = Parameter(BuiltinDescriptor::kArgumentsCount);
  CodeStubArguments args(this, ChangeInt32ToIntPtr(argc));

  Node* const receiver = args.GetReceiver();
  Node* const key = args.GetOptionalArgumentValue(kKeyArg, UndefinedConstant());
  Node* const context = Parameter(BuiltinDescriptor::kContext);

  ThrowIfNotInstanceType(context, receiver, JS_MAP_TYPE, "Map.prototype.get");

  Label exit(this);
  VARIABLE(var_value, MachineRepresentation::kTagged, UndefinedConstant());

  Node* const table = LoadObjectField(receiver, JSMap::kTableOffset);
  CSA_ASSERT(this, WordEqual(LoadMap(table), OrderedHashTableMapConstant()));

  Node* const num_buckets = GetBucketCount(table);
  CSA_ASSERT(this, TaggedIsSmi(num_buckets));

  Node* const hash = GetExistingHash(context, key);
  CSA_ASSERT(this, Word32Or(IsUndefined(hash), TaggedIsSmi(hash)));
  GotoIf(IsUndefined(hash), &exit);

  Node* const entry = FindEntry(table, num_buckets, key, hash);
  CSA_ASSERT(this, TaggedIsSmi(entry));
  GotoIfNot(TaggedIsPositiveSmi(entry), &exit);

  Node* const value = GetValue(table, entry, num_buckets);
  var_value.Bind(value);
  Goto(&exit);

  BIND(&exit);
  args.PopAndReturn(var_value.value());
}

}  // namespace internal
}  // namespace v8
