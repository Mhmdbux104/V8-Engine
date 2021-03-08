// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/cctest/test-swiss-name-dictionary-infra.h"

namespace v8 {
namespace internal {
namespace test_swiss_hash_table {

namespace {
std::vector<PropertyDetails> make_distinct_details() {
  std::vector<PropertyDetails> result(32, PropertyDetails::Empty());

  int i = 0;
  for (PropertyKind kind : {PropertyKind::kAccessor, PropertyKind::kAccessor}) {
    for (PropertyConstness constness :
         {PropertyConstness::kConst, PropertyConstness::kMutable}) {
      for (bool writeable : {true, false}) {
        for (bool enumerable : {true, false}) {
          for (bool configurable : {true, false}) {
            uint8_t attrs = static_cast<uint8_t>(PropertyAttributes::NONE);
            if (!writeable) attrs |= PropertyAttributes::READ_ONLY;
            if (!enumerable) {
              attrs |= PropertyAttributes::DONT_ENUM;
            }
            if (!configurable) {
              attrs |= PropertyAttributes::DONT_DELETE;
            }
            PropertyAttributes attributes =
                static_cast<PropertyAttributes>(attrs);
            PropertyDetails details(kind, attributes,
                                    PropertyCellType::kNoCell);
            details = details.CopyWithConstness(constness);
            result[i++] = details;
          }
        }
      }
    }
  }
  return result;
}

}  // namespace

// To enable more specific testing, we allow overriding the H1 and H2 hashes for
// a key before adding it to the SwissNameDictionary. The necessary overriding
// of the stored hash happens here. Such keys with faked hashes must still be
// normalized, but we cannot rely on the StringTable to store and retrieve the
// normalized version of each key because it would try to search for the given
// key using it's real hash and would fail to find it (because we faked the
// hash). Therefore, we maintain our own cache, storing for each std::string
// key the corresponding normalized Handle<String> key. This means that within a
// given TestSequence, we cannot use the same (std::string) key with different
// faked hashes.
Handle<String> RuntimeTestRunner::create_key_with_hash(Isolate* isolate,
                                                       KeyCache& keys, Key key

) {
  Handle<String> key_internalized;
  auto iter = keys.find(key.str);

  if (iter == keys.end()) {
    // We haven't seen the the given string as a key in the current
    // TestSequence. Create a normalized version of it, fake its hash if
    // requested and cache it.

    key_internalized =
        isolate->factory()->InternalizeUtf8String(key.str.c_str());

    // If this fails then the given key is in the builtin StringTable in RO
    // space and we cannot fake its hash.
    DCHECK(!IsReadOnlyHeapObject(*key_internalized));

    CachedKey new_info = {key_internalized, key.h1_override, key.h2_override};
    keys[key.str] = new_info;

    if (key.h1_override || key.h2_override) {
      uint32_t actual_hash = key_internalized->hash();
      int fake_hash = actual_hash;
      if (key.h1_override) {
        uint32_t override_with = key.h1_override.value().value;  // | (1 << 21);
        fake_hash = (override_with << swiss_table::kH2Bits) |
                    swiss_table::H2(actual_hash);
      }
      if (key.h2_override) {
        fake_hash &= 1 << swiss_table::kH2Bits;
        fake_hash |= swiss_table::H2(key.h2_override.value().value);
      }

      // Prepare what to put into the hash field.
      uint32_t hash_field = fake_hash << Name::kHashShift;

      key_internalized->set_raw_hash_field(hash_field);
      DCHECK_EQ(fake_hash, key_internalized->hash());
    }

    return key_internalized;
  } else {
    // We've seen this key before. Return the cached version.
    CachedKey& cached_info = iter->second;

    // Internal sanity check: Make sure that we didn't request something else
    // w.r.t. hash faking when using this key before. If so, the test case would
    // make inconsistent assumptions about how the hashes should be faked and be
    // broken.
    DCHECK_EQ(cached_info.h1_override, key.h1_override);
    DCHECK_EQ(cached_info.h2_override, key.h2_override);

    return cached_info.internalized_key;
  }
}

template <typename TestRunner>
const std::vector<int>
    TestSequence<TestRunner>::interesting_initial_capacities = {
        4,
        8,
        16,
        128,
        1 << (sizeof(uint16_t) * 8),
        1 << (sizeof(uint16_t) * 8 + 1)};

template <typename TestRunner>
const std::vector<PropertyDetails>
    TestSequence<TestRunner>::distinct_property_details =
        make_distinct_details();

void RuntimeTestRunner::Add(Handle<Name> key, Handle<Object> value,
                            PropertyDetails details) {
  Handle<SwissNameDictionary> updated_table =
      SwissNameDictionary::Add(isolate_, this->table, key, value, details);
  this->table = updated_table;
}

InternalIndex RuntimeTestRunner::FindEntry(Handle<Name> key) {
  return table->FindEntry(isolate_, key);
}

Handle<FixedArray> RuntimeTestRunner::GetData(InternalIndex entry) {
  if (entry.is_found()) {
    Handle<FixedArray> data = isolate_->factory()->NewFixedArray(3);
    data->set(0, table->KeyAt(entry));
    data->set(1, table->ValueAt(entry));
    data->set(2, table->DetailsAt(entry).AsSmi());
    return data;
  } else {
    return handle(ReadOnlyRoots(isolate_).empty_fixed_array(), isolate_);
  }
}

void RuntimeTestRunner::Put(InternalIndex entry, Handle<Object> new_value,
                            PropertyDetails new_details) {
  CHECK(entry.is_found());

  table->ValueAtPut(entry, *new_value);
  table->DetailsAtPut(entry, new_details);
}

void RuntimeTestRunner::Delete(InternalIndex entry) {
  CHECK(entry.is_found());
  table = table->DeleteEntry(isolate_, table, entry);
}

void RuntimeTestRunner::CheckCounts(base::Optional<int> capacity,
                                    base::Optional<int> elements,
                                    base::Optional<int> deleted) {
  if (capacity.has_value()) CHECK_EQ(capacity.value(), table->Capacity());
  if (elements.has_value())
    CHECK_EQ(elements.value(), table->NumberOfElements());
  if (deleted.has_value())
    CHECK_EQ(deleted.value(), table->NumberOfDeletedElements());
}

void RuntimeTestRunner::CheckEnumerationOrder(
    std::vector<std::string> expected_keys) {
  ReadOnlyRoots roots(isolate_);
  int i = 0;
  for (InternalIndex index : table->IterateEntriesOrdered()) {
    Object key;
    if (table->ToKey(roots, index, &key)) {
      CHECK_LT(i, expected_keys.size());
      Handle<String> expected_key = RuntimeTestRunner::create_key_with_hash(
          isolate_, this->keys_, Key{expected_keys[i]});

      CHECK_EQ(key, *expected_key);
      ++i;
    }
  }
  CHECK_EQ(i, expected_keys.size());
}

void RuntimeTestRunner::RehashInplace() { table->Rehash(isolate_); }

void RuntimeTestRunner::Shrink() {
  table = SwissNameDictionary::Shrink(isolate_, table);
}

void RuntimeTestRunner::CheckCopy() {
  Handle<SwissNameDictionary> copy =
      SwissNameDictionary::ShallowCopy(isolate_, table);

  CHECK(table->EqualsForTesting(*copy));
}

void RuntimeTestRunner::VerifyHeap() {
#if VERIFY_HEAP
  table->SwissNameDictionaryVerify(isolate_, true);
#endif
}

void RuntimeTestRunner::PrintTable() {
#ifdef OBJECT_PRINT
  table->SwissNameDictionaryPrint(std::cout);
#endif
}

// TODO(v8:11330): Currently, the CSATestRunner isn't doing much, except
// generating runtime calls. That will change once we have the CSA
// implementations ready.
CSATestRunner::CSATestRunner(Isolate* isolate, int initial_capacity,
                             KeyCache& keys)
    : isolate_{isolate},
      reference_{isolate, initial_capacity, keys},
      find_entry_ft_(create_find_entry(isolate), kFindEntryParams),
      get_data_ft_(create_get_data(isolate), kGetDataParams),
      put_ft_{create_put(isolate), kPutParams},
      delete_ft_{create_delete(isolate), kDeleteParams},
      add_ft_{create_add(isolate), kAddParams},
      allocate_ft_{create_allocate(isolate), kAllocateParams} {
  int at_least_space_for =
      SwissNameDictionary::MaxUsableCapacity(initial_capacity);
  Allocate(handle(Smi::FromInt(at_least_space_for), isolate));
}

void CSATestRunner::Add(Handle<Name> key, Handle<Object> value,
                        PropertyDetails details) {
  reference_.Add(key, value, details);

  Handle<Smi> details_smi = handle(details.AsSmi(), isolate_);
  table =
      add_ft_.CallChecked<SwissNameDictionary>(table, key, value, details_smi);

  CheckAgainstReference();
}

void CSATestRunner::Allocate(Handle<Smi> capacity) {
  table = allocate_ft_.CallChecked<SwissNameDictionary>(capacity);

  CheckAgainstReference();
}

InternalIndex CSATestRunner::FindEntry(Handle<Name> key) {
  Handle<Smi> index = find_entry_ft_.CallChecked<Smi>(table, key);
  if (index->value() == SwissNameDictionary::kNotFoundSentinel) {
    return InternalIndex::NotFound();
  } else {
    return InternalIndex(index->value());
  }
}

Handle<FixedArray> CSATestRunner::GetData(InternalIndex entry) {
  DCHECK(entry.is_found());

  return get_data_ft_.CallChecked<FixedArray>(
      table, handle(Smi::FromInt(entry.as_int()), isolate_));
}

void CSATestRunner::CheckCounts(base::Optional<int> capacity,
                                base::Optional<int> elements,
                                base::Optional<int> deleted) {
  // TODO(v8:11330) Do actual check here once CSA/Torque version exists.
  CheckAgainstReference();
}

void CSATestRunner::CheckEnumerationOrder(
    std::vector<std::string> expected_keys) {
  // TODO(v8:11330) Do actual check here once CSA/Torque version exists.
  CheckAgainstReference();
}

void CSATestRunner::Put(InternalIndex entry, Handle<Object> new_value,
                        PropertyDetails new_details) {
  DCHECK(entry.is_found());
  reference_.Put(entry, new_value, new_details);

  Handle<Smi> entry_smi = handle(Smi::FromInt(entry.as_int()), isolate_);
  Handle<Smi> details_smi = handle(new_details.AsSmi(), isolate_);

  put_ft_.Call(table, entry_smi, new_value, details_smi);

  CheckAgainstReference();
}

void CSATestRunner::Delete(InternalIndex entry) {
  DCHECK(entry.is_found());

  reference_.Delete(entry);

  Handle<Smi> entry_smi = handle(Smi::FromInt(entry.as_int()), isolate_);
  table = delete_ft_.CallChecked<SwissNameDictionary>(table, entry_smi);
  CheckAgainstReference();
}

void CSATestRunner::RehashInplace() {
  // There's no CSA version of this. Use IsRuntimeTest to ensure that we only
  // run a test using this if it's a runtime test.
  UNREACHABLE();
}

void CSATestRunner::Shrink() {
  // There's no CSA version of this. Use IsRuntimeTest to ensure that we only
  // run a test using this if it's a runtime test.
  UNREACHABLE();
}

void CSATestRunner::CheckCopy() {
  // TODO(v8:11330) Do actual check here once CSA/Torque version exists.
}

void CSATestRunner::VerifyHeap() {
#if VERIFY_HEAP
  table->SwissNameDictionaryVerify(isolate_, true);
#endif
}

void CSATestRunner::PrintTable() {
#ifdef OBJECT_PRINT
  table->SwissNameDictionaryPrint(std::cout);
#endif
}

Handle<Code> CSATestRunner::create_find_entry(Isolate* isolate) {
  STATIC_ASSERT(kFindEntryParams == 2);  // (table, key)
  compiler::CodeAssemblerTester asm_tester(isolate, kFindEntryParams + 1);
  CodeStubAssembler m(asm_tester.state());
  {
    TNode<SwissNameDictionary> table = m.Parameter<SwissNameDictionary>(1);
    TNode<Name> key = m.Parameter<Name>(2);

    TNode<Smi> index = m.CallRuntime<Smi>(Runtime::kSwissTableFindEntry,
                                          m.NoContextConstant(), table, key);

    m.Return(index);
  }

  return asm_tester.GenerateCodeCloseAndEscape();
}

Handle<Code> CSATestRunner::create_get_data(Isolate* isolate) {
  STATIC_ASSERT(kGetDataParams == 2);  // (table, entry)
  compiler::CodeAssemblerTester asm_tester(isolate, kGetDataParams + 1);
  CodeStubAssembler m(asm_tester.state());
  using Label = compiler::CodeAssemblerLabel;
  {
    TNode<SwissNameDictionary> table = m.Parameter<SwissNameDictionary>(1);
    TNode<Smi> index = m.Parameter<Smi>(2);

    Label not_found(&m);

    m.GotoIf(m.SmiEqual(index,
                        m.SmiConstant(SwissNameDictionary::kNotFoundSentinel)),
             &not_found);

    TNode<FixedArray> data = m.AllocateZeroedFixedArray(m.IntPtrConstant(3));

    TNode<Object> key = m.CallRuntime(Runtime::kSwissTableKeyAt,
                                      m.NoContextConstant(), table, index);
    TNode<Object> value = m.CallRuntime(Runtime::kSwissTableValueAt,
                                        m.NoContextConstant(), table, index);
    TNode<Smi> details = m.UncheckedCast<Smi>(m.CallRuntime(
        Runtime::kSwissTableDetailsAt, m.NoContextConstant(), table, index));

    m.StoreFixedArrayElement(data, 0, key);
    m.StoreFixedArrayElement(data, 1, value);
    m.StoreFixedArrayElement(data, 2, details);

    m.Return(data);

    m.Bind(&not_found);

    m.Return(m.EmptyFixedArrayConstant());
  }
  return asm_tester.GenerateCodeCloseAndEscape();
}

Handle<Code> CSATestRunner::create_put(Isolate* isolate) {
  STATIC_ASSERT(kPutParams == 4);  // (table, entry, value, details)
  compiler::CodeAssemblerTester asm_tester(isolate, kPutParams + 1);
  CodeStubAssembler m(asm_tester.state());
  {
    TNode<SwissNameDictionary> table = m.Parameter<SwissNameDictionary>(1);
    TNode<Smi> entry = m.Parameter<Smi>(2);
    TNode<Object> value = m.Parameter<Object>(3);
    TNode<Smi> details = m.Parameter<Smi>(4);

    m.CallRuntime(Runtime::kSwissTableUpdate, m.NoContextConstant(), table,
                  entry, value, details);
    m.Return(m.UndefinedConstant());
  }
  return asm_tester.GenerateCodeCloseAndEscape();
}

Handle<Code> CSATestRunner::create_delete(Isolate* isolate) {
  STATIC_ASSERT(kDeleteParams == 2);  // (table, entry)
  compiler::CodeAssemblerTester asm_tester(isolate, kDeleteParams + 1);
  CodeStubAssembler m(asm_tester.state());
  {
    TNode<SwissNameDictionary> table = m.Parameter<SwissNameDictionary>(1);
    TNode<Smi> entry = m.Parameter<Smi>(2);

    TNode<SwissNameDictionary> new_table = m.CallRuntime<SwissNameDictionary>(
        Runtime::kSwissTableDelete, m.NoContextConstant(), table, entry);

    m.Return(new_table);
  }
  return asm_tester.GenerateCodeCloseAndEscape();
}

Handle<Code> CSATestRunner::create_add(Isolate* isolate) {
  STATIC_ASSERT(kAddParams == 4);  // (table, key, value, details)
  compiler::CodeAssemblerTester asm_tester(isolate, kAddParams + 1);
  CodeStubAssembler m(asm_tester.state());
  {
    TNode<SwissNameDictionary> table = m.Parameter<SwissNameDictionary>(1);
    TNode<Name> key = m.Parameter<Name>(2);
    TNode<Object> value = m.Parameter<Object>(3);
    TNode<Smi> details = m.Parameter<Smi>(4);

    TNode<SwissNameDictionary> new_table = m.CallRuntime<SwissNameDictionary>(
        Runtime::kSwissTableAdd, m.NoContextConstant(), table, key, value,
        details);

    m.Return(new_table);
  }
  return asm_tester.GenerateCodeCloseAndEscape();
}

Handle<Code> CSATestRunner::create_allocate(Isolate* isolate) {
  STATIC_ASSERT(kAllocateParams == 1);  // (capacity)
  compiler::CodeAssemblerTester asm_tester(isolate, kAllocateParams + 1);
  CodeStubAssembler m(asm_tester.state());
  {
    TNode<Smi> at_least_space_for = m.Parameter<Smi>(1);

    TNode<SwissNameDictionary> table = m.CallRuntime<SwissNameDictionary>(
        Runtime::kSwissTableAllocate, m.NoContextConstant(),
        at_least_space_for);

    m.Return(table);
  }
  return asm_tester.GenerateCodeCloseAndEscape();
}

void CSATestRunner::CheckAgainstReference() {
  CHECK(table->EqualsForTesting(*reference_.table));
}

template class TestSequence<RuntimeTestRunner>;
template class TestSequence<CSATestRunner>;

}  // namespace test_swiss_hash_table
}  // namespace internal
}  // namespace v8
