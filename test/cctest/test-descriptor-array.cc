// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/logging.h"
#include "src/common/globals.h"
#include "src/objects/descriptor-array.h"
#include "src/objects/property-details.h"
#include "src/objects/string-inl.h"
#include "src/objects/transitions-inl.h"
#include "test/cctest/cctest.h"
#include "test/cctest/test-transitions.h"

namespace v8 {
namespace internal {

namespace {

Handle<Name> NewNameWithHash(Isolate* isolate, const char* str, uint32_t hash,
                             bool is_integer) {
  uint32_t hash_field = hash << Name::kHashShift;

  static_assert(Name::kNofHashBitFields == 2, "This test needs updating");
  static_assert(Name::kHashNotComputedMask == 1, "This test needs updating");
  static_assert(Name::kIsNotIntegerIndexMask == 2, "This test needs updating");

  if (!is_integer) {
    hash_field |= Name::kIsNotIntegerIndexMask;
  }
  Handle<Name> name = isolate->factory()->NewOneByteInternalizedString(
      OneByteVector(str), hash_field);
  name->set_raw_hash_field(hash_field);
  CHECK(name->IsUniqueName());
  return name;
}

void CheckDescriptorArrayLookups(DescriptorArray descriptors,
                                 std::vector<Handle<Name>>& names) {
  DisallowHeapAllocation no_gc;
  DCHECK(descriptors.IsSortedNoDuplicates());
  int nof_descriptors = descriptors.number_of_descriptors();

  for (size_t i = 0; i < names.size(); ++i) {
    Name name = *names[i];
    InternalIndex index = descriptors.Search(name, nof_descriptors, false);
    CHECK(index.is_found());
    CHECK_EQ(i, index.as_uint32());
  }
}

void CheckTransitionArrayLookups(TransitionsAccessor& transitions,
                                 std::vector<Handle<Map>>& maps) {
  DisallowHeapAllocation no_gc;
  DCHECK(transitions.IsSortedNoDuplicates());

  for (size_t i = 0; i < maps.size(); ++i) {
    Map expected_map = *maps[i];
    Name name = expected_map.instance_descriptors(kRelaxedLoad)
                    .GetKey(expected_map.LastAdded());
    Map map = transitions.SearchTransition(name, PropertyKind::kData, NONE);
    CHECK(!map.is_null());
    CHECK_EQ(expected_map, map);
  }
}

}  // namespace

TEST(DescriptorArrayHashCollisionMassive) {
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();
  HandleScope handle_scope(isolate);

  static_assert(Name::kNofHashBitFields == 2, "This test needs updating");

  std::vector<Handle<Name>> names;

  // Use the same hash value for all names.
  uint32_t hash =
      static_cast<uint32_t>(isolate->GenerateIdentityHash(Name::kHashBitMask));

  for (int i = 0; i < kMaxNumberOfDescriptors / 2; ++i) {
    // Add pairs of names having the same base hash value but having different
    // values of is_integer bit.
    bool first_is_integer = (i & 1) != 0;
    bool second_is_integer = (i & 2) != 0;

    names.push_back(NewNameWithHash(isolate, "a", hash, first_is_integer));
    names.push_back(NewNameWithHash(isolate, "b", hash, second_is_integer));
  }

  // Create descriptor array with the created names by appending fields to some
  // map. DescriptorArray marking relies on the fact that it's attached to an
  // owning map.
  Handle<Map> map = Map::Create(isolate, 0);

  Handle<FieldType> any_type = FieldType::Any(isolate);

  for (size_t i = 0; i < names.size(); ++i) {
    map = Map::CopyWithField(isolate, map, names[i], any_type, NONE,
                             PropertyConstness::kMutable,
                             Representation::Tagged(), OMIT_TRANSITION)
              .ToHandleChecked();
  }

  CheckDescriptorArrayLookups(map->instance_descriptors(kRelaxedLoad), names);

  // Sort descriptor array and check it again.
  map->instance_descriptors(kRelaxedLoad).Sort();
  CheckDescriptorArrayLookups(map->instance_descriptors(kRelaxedLoad), names);
}

TEST(DescriptorArrayHashCollision) {
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();
  HandleScope handle_scope(isolate);

  static_assert(Name::kNofHashBitFields == 2, "This test needs updating");

  std::vector<Handle<Name>> names;
  uint32_t hash = 0;

  for (int i = 0; i < kMaxNumberOfDescriptors / 2; ++i) {
    if (i % 2 == 0) {
      // Change hash value for every pair of names.
      hash = static_cast<uint32_t>(
          isolate->GenerateIdentityHash(Name::kHashBitMask));
    }

    // Add pairs of names having the same base hash value but having different
    // values of is_integer bit.
    bool first_is_integer = (i & 1) != 0;
    bool second_is_integer = (i & 2) != 0;

    names.push_back(NewNameWithHash(isolate, "a", hash, first_is_integer));
    names.push_back(NewNameWithHash(isolate, "b", hash, second_is_integer));
  }

  // Create descriptor array with the created names by appending fields to some
  // map. DescriptorArray marking relies on the fact that it's attached to an
  // owning map.
  Handle<Map> map = Map::Create(isolate, 0);

  Handle<FieldType> any_type = FieldType::Any(isolate);

  for (size_t i = 0; i < names.size(); ++i) {
    map = Map::CopyWithField(isolate, map, names[i], any_type, NONE,
                             PropertyConstness::kMutable,
                             Representation::Tagged(), OMIT_TRANSITION)
              .ToHandleChecked();
  }

  CheckDescriptorArrayLookups(map->instance_descriptors(kRelaxedLoad), names);

  // Sort descriptor array and check it again.
  map->instance_descriptors(kRelaxedLoad).Sort();
  CheckDescriptorArrayLookups(map->instance_descriptors(kRelaxedLoad), names);
}

TEST(TransitionArrayHashCollisionMassive) {
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();
  HandleScope handle_scope(isolate);

  static_assert(Name::kNofHashBitFields == 2, "This test needs updating");

  std::vector<Handle<Name>> names;

  // Use the same hash value for all names.
  uint32_t hash =
      static_cast<uint32_t>(isolate->GenerateIdentityHash(Name::kHashBitMask));

  for (int i = 0; i < TransitionsAccessor::kMaxNumberOfTransitions / 2; ++i) {
    // Add pairs of names having the same base hash value but having different
    // values of is_integer bit.
    bool first_is_integer = (i & 1) != 0;
    bool second_is_integer = (i & 2) != 0;

    names.push_back(NewNameWithHash(isolate, "a", hash, first_is_integer));
    names.push_back(NewNameWithHash(isolate, "b", hash, second_is_integer));
  }

  // Create transitions for each name.
  Handle<Map> root_map = Map::Create(isolate, 0);

  std::vector<Handle<Map>> maps;

  Handle<FieldType> any_type = FieldType::Any(isolate);

  for (size_t i = 0; i < names.size(); ++i) {
    Handle<Map> map =
        Map::CopyWithField(isolate, root_map, names[i], any_type, NONE,
                           PropertyConstness::kMutable,
                           Representation::Tagged(), INSERT_TRANSITION)
            .ToHandleChecked();
    maps.push_back(map);
  }

  DisallowHeapAllocation no_gc;
  TestTransitionsAccessor transitions(isolate, *root_map, &no_gc);

  CheckTransitionArrayLookups(transitions, maps);

  // Sort descriptor array and check it again.
  transitions.transitions().Sort();
  CheckTransitionArrayLookups(transitions, maps);
}

TEST(TransitionArrayHashCollision) {
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();
  HandleScope handle_scope(isolate);

  static_assert(Name::kNofHashBitFields == 2, "This test needs updating");

  std::vector<Handle<Name>> names;

  // Use the same hash value for all names.
  uint32_t hash =
      static_cast<uint32_t>(isolate->GenerateIdentityHash(Name::kHashBitMask));

  for (int i = 0; i < TransitionsAccessor::kMaxNumberOfTransitions / 2; ++i) {
    if (i % 2 == 0) {
      // Change hash value for every pair of names.
      hash = static_cast<uint32_t>(
          isolate->GenerateIdentityHash(Name::kHashBitMask));
    }
    // Add pairs of names having the same base hash value but having different
    // values of is_integer bit.
    bool first_is_integer = (i & 1) != 0;
    bool second_is_integer = (i & 2) != 0;

    names.push_back(NewNameWithHash(isolate, "a", hash, first_is_integer));
    names.push_back(NewNameWithHash(isolate, "b", hash, second_is_integer));
  }

  // Create transitions for each name.
  Handle<Map> root_map = Map::Create(isolate, 0);

  std::vector<Handle<Map>> maps;

  Handle<FieldType> any_type = FieldType::Any(isolate);

  for (size_t i = 0; i < names.size(); ++i) {
    Handle<Map> map =
        Map::CopyWithField(isolate, root_map, names[i], any_type, NONE,
                           PropertyConstness::kMutable,
                           Representation::Tagged(), INSERT_TRANSITION)
            .ToHandleChecked();
    maps.push_back(map);
  }

  DisallowHeapAllocation no_gc;
  TestTransitionsAccessor transitions(isolate, *root_map, &no_gc);

  CheckTransitionArrayLookups(transitions, maps);

  // Sort descriptor array and check it again.
  transitions.transitions().Sort();
  CheckTransitionArrayLookups(transitions, maps);
}

}  // namespace internal
}  // namespace v8
