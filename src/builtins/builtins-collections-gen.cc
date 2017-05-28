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

class CollectionsBuiltinsAssembler : public CodeStubAssembler {
 public:
  explicit CollectionsBuiltinsAssembler(compiler::CodeAssemblerState* state)
      : CodeStubAssembler(state) {}

 protected:
  Node* AllocateJSMap(Node* js_map_function);
  Node* GetBucketCount(Node* table);
  Node* GetExistingHash(Node* context, Node* key);
  Node* EntryToIndex(Node* entry, Node* numBuckets);
  Node* HashToEntry(Node* table, Node* hash, Node* numBuckets);
  Node* MapGetKey(Node* table, Node* entry, Node* numBuckets);
  Node* MapGetNext(Node* table, Node* entry, Node* numBuckets);
  Node* MapGetEntry(Node* table, Node* numBuckets, Node* key, Node* hash);
  Node* MapGetValue(Node* table, Node* entry, Node* numBuckets);
};

Node* CollectionsBuiltinsAssembler::GetBucketCount(Node* table) {
  Node* const kNumberOfBucketsIndex =
      IntPtrConstant(OrderedHashMap::kNumberOfBucketsIndex);
  return LoadFixedArrayElement(table, kNumberOfBucketsIndex);
}

Node* CollectionsBuiltinsAssembler::EntryToIndex(Node* entry,
                                                 Node* numBuckets) {
  CSA_ASSERT(this, TaggedIsSmi(entry));
  Node* const HashTableStartIndex =
      SmiConstant(OrderedHashMap::kHashTableStartIndex);
  Node* const DataTableStartIndex = SmiAdd(HashTableStartIndex, numBuckets);

  Node* const EntrySize = SmiConstant(OrderedHashMap::kEntrySize);
  Node* const DataTableEntryIndex = SmiMul(entry, EntrySize);

  Node* const index = SmiAdd(DataTableStartIndex, DataTableEntryIndex);

  return index;
}

Node* CollectionsBuiltinsAssembler::HashToEntry(Node* table, Node* hash,
                                                Node* numBuckets) {
  Node* const bucket = SmiAnd(hash, SmiSub(numBuckets, SmiConstant(1)));
  Node* const index =
      SmiAdd(SmiConstant(OrderedHashMap::kHashTableStartIndex), bucket);
  const ParameterMode mode = SMI_PARAMETERS;
  return LoadFixedArrayElement(table, index, 0, mode);
}

Node* CollectionsBuiltinsAssembler::MapGetValue(Node* table, Node* entry,
                                                Node* numBuckets) {
  CSA_ASSERT(this, TaggedIsSmi(entry));
  Node* const index = EntryToIndex(entry, numBuckets);
  const ParameterMode mode = SMI_PARAMETERS;
  Node* const value =
      LoadFixedArrayElement(table, SmiAdd(index, SmiConstant(1)), 0, mode);
  return value;
}

Node* CollectionsBuiltinsAssembler::MapGetKey(Node* table, Node* entry,
                                              Node* numBuckets) {
  CSA_ASSERT(this, TaggedIsSmi(entry));
  Node* const index = EntryToIndex(entry, numBuckets);
  const ParameterMode mode = SMI_PARAMETERS;
  Node* const value = LoadFixedArrayElement(table, index, 0, mode);
  return value;
}

Node* CollectionsBuiltinsAssembler::MapGetNext(Node* table, Node* entry,
                                               Node* numBuckets) {
  CSA_ASSERT(this, TaggedIsSmi(entry));
  Node* const index = EntryToIndex(entry, numBuckets);
  const ParameterMode mode = SMI_PARAMETERS;
  Node* const value =
      LoadFixedArrayElement(table, SmiAdd(index, SmiConstant(2)), 0, mode);
  return value;
}

Node* CollectionsBuiltinsAssembler::GetExistingHash(Node* context, Node* key) {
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
    var_hash.Bind(SmiTag(ComputeIntegerHash(SmiUntag(key), seed)));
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
  return var_hash.value();
}

Node* CollectionsBuiltinsAssembler::MapGetEntry(Node* table, Node* numBuckets,
                                                Node* key, Node* hash) {
  Node* entry = HashToEntry(table, hash, numBuckets);
  VARIABLE(var_entry, MachineRepresentation::kTagged, entry);

  Label exit(this);
  GotoIfNot(TaggedIsPositiveSmi(entry), &exit);

  Node* candidate = MapGetKey(table, entry, numBuckets);
  GotoIf(WordEqual(StrictEqual(candidate, key), BooleanConstant(true)), &exit);

  Node* key_is_nan = WordEqual(NanConstant(), key);

  Label loop(this, &var_entry);
  Goto(&loop);

  BIND(&loop);
  {
    Node* is_nan = WordEqual(NanConstant(), candidate);
    GotoIf(Word32And(key_is_nan, is_nan), &exit);

    entry = MapGetNext(table, var_entry.value(), numBuckets);
    var_entry.Bind(entry);

    GotoIfNot(TaggedIsPositiveSmi(entry), &exit);

    candidate = MapGetKey(table, entry, numBuckets);

    GotoIf(WordEqual(StrictEqual(candidate, key), BooleanConstant(true)),
           &exit);
    Goto(&loop);
  }

  BIND(&exit);
  return var_entry.value();
}

Node* CollectionsBuiltinsAssembler::AllocateJSMap(Node* js_map_function) {
  Node* const initial_map = LoadObjectField(
      js_map_function, JSFunction::kPrototypeOrInitialMapOffset);
  Node* const instance = AllocateJSObjectFromMap(initial_map);

  StoreObjectFieldRoot(instance, JSMap::kTableOffset,
                       Heap::kUndefinedValueRootIndex);

  return instance;
}

TF_BUILTIN(MapConstructor, CollectionsBuiltinsAssembler) {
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

TF_BUILTIN(MapGet, CollectionsBuiltinsAssembler) {
  Node* const receiver = Parameter(Descriptor::kReceiver);
  Node* const key = Parameter(Descriptor::kKey);
  Node* const context = Parameter(Descriptor::kContext);

  ThrowIfNotInstanceType(context, receiver, JS_MAP_TYPE, "Map.prototype.get");

  Label exit(this);
  VARIABLE(var_value, MachineRepresentation::kTagged, UndefinedConstant());

  Node* const table = LoadObjectField(receiver, JSMap::kTableOffset);
  Print("table: ", table);
  Node* const numBuckets = GetBucketCount(table);

  Node* const hash = GetExistingHash(context, key);
  GotoIf(IsUndefined(hash), &exit);

  Node* const entry = MapGetEntry(table, numBuckets, key, hash);
  GotoIfNot(TaggedIsPositiveSmi(entry), &exit);

  Node* const value = MapGetValue(table, entry, numBuckets);
  var_value.Bind(value);
  Goto(&exit);

  BIND(&exit);
  Return(var_value.value());
}

}  // namespace internal
}  // namespace v8
