// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TEST_CCTEST_TEST_SWISS_HASH_TABLE_SHARED_TESTS_H_
#define V8_TEST_CCTEST_TEST_SWISS_HASH_TABLE_SHARED_TESTS_H_

#include <algorithm>

#include "test/cctest/test-swiss-name-dictionary-infra.h"

// FIXME: Now that linking problem with SwissNameDictionary::kInitialCapacity is
// solved, use it instead of hardcoding its value.

namespace v8 {
namespace internal {
namespace test_swiss_hash_table {

// The name of the test-*.cc file that executes the tests below with the
// RuntimeTestRunner.
extern const char kRuntimeTestFileName[];

// The name of the test-*.cc file that executes the tests below with the
// CSATestRunner.
extern const char kCSATestFileName[];

// This class  contains test cases for SwissNameDictionary that can be executed
// by different "test runners", which are supplied as a template parameter. The
// TestRunner determines how the operations on dictionaries are actually
// executed. Currently there are two TestRunners: RuntimeTestRunner calls C++
// functions, whereas CSATestRunner executes dictionary operations by executiong
// CSA-generated code.
// To execute the tests, just create an instance of the class below with an
// appropriate TestRunner.
// Whenever creating an instance of this class in a file bar.cc, the template
// parameter |kTestFileName| should be set to the name of the file that
// *instantiates the class* (i.e., "bar.cc"). This ensures that the tests
// defined below are then registred within the overall cctest machinery as if
// they were directly written within bar.cc.
template <typename TestRunner, char const* kTestFileName>
struct SharedSwissTableTests {
  STATIC_ASSERT((std::is_same<TestRunner, RuntimeTestRunner>::value) ||
                (std::is_same<TestRunner, CSATestRunner>::value));

  SharedSwissTableTests() {
    CHECK(kTestFileName == kRuntimeTestFileName ||
          kTestFileName == kCSATestFileName);
  }

  using TS = TestSequence<TestRunner>;

  // Helpers

  static void AddAtBoundaries(TS& s, bool check) {
    int capacity = s.initial_capacity;
    DCHECK_GE(capacity, 4);

    std::vector<int> interesting_indices = s.boundary_indices(capacity);
    int size = static_cast<int>(interesting_indices.size());
    if (check) s.CheckCounts(capacity, 0, 0);

    int count = 0;
    for (int index : interesting_indices) {
      std::string key = std::string("k") + std::to_string(index);
      std::string value = std::string("v") + std::to_string(index);
      PropertyDetails details = TS::distinct_property_details.at(count++);
      s.Add(Key{key, FakeH1{index}}, value, details);
    }
    if (check) {
      count = 0;
      for (int index : interesting_indices) {
        std::string key = std::string("k") + std::to_string(index);
        std::string value = std::string("v") + std::to_string(index);
        PropertyDetails details = TS::distinct_property_details.at(count++);
        s.CheckDataAtKey(Key{key, FakeH1{index}}, InternalIndex(index), value,
                         details);
      }
      s.CheckCounts(capacity, size, 0);
    }
  }

  static void AddMultiple(TS& s, int count, std::string key_prefix = "key",
                          std::string value_prefix = "value",
                          int details_offset = 0) {
    for (int i = 0; i < count; ++i) {
      std::string key = key_prefix + std::to_string(i);
      std::string value = value_prefix + std::to_string(i);
      int details_index =
          (details_offset + i) % TS::distinct_property_details.size();
      PropertyDetails d = TS::distinct_property_details[details_index];
      s.Add(Key{key}, value, d);
    }
  }

  static void CheckMultiple(TS& s, int count, std::string key_prefix = "key",
                            std::string value_prefix = "value",
                            int details_offset = 0, bool check_counts = true) {
    DCHECK_LE(count,
              SwissNameDictionary::MaxUsableCapacity(s.initial_capacity));

    std::vector<std::string> expected_keys;
    for (int i = 0; i < count; ++i) {
      std::string key = key_prefix + std::to_string(i);
      expected_keys.push_back(key);
      std::string value = value_prefix + std::to_string(i);
      int details_index =
          (details_offset + i) % TS::distinct_property_details.size();
      PropertyDetails d = TS::distinct_property_details[details_index];
      s.CheckDataAtKey(Key{key}, NoIndex, value, d);
    }
    if (check_counts) {
      s.CheckCounts(s.initial_capacity, count, 0);
    }
    s.CheckEnumerationOrder(expected_keys);
  }

  // Actual tests

  MEMBER_TEST(Allocation) {
    TS::WithAllInterestingInitialCapacities([](TS& s) {
      // The test runner does the allocation automatically.
      s.CheckCounts(s.initial_capacity, 0, 0);
      s.VerifyHeap();
    });
  }

  MEMBER_TEST(SimpleAdd) {
    TS::WithInitialCapacity(4, [](TS& s) {
      Handle<String> key1 = s.isolate->factory()->InternalizeUtf8String("foo");
      Handle<String> value1 =
          s.isolate->factory()->InternalizeUtf8String("bar");
      PropertyDetails details1 =
          PropertyDetails(PropertyKind::kData, PropertyAttributes::DONT_DELETE,
                          PropertyCellType::kNoCell);

      s.CheckCounts(4, 0, 0);
      s.CheckKeyAbsent(key1);

      s.Add(key1, value1, details1);
      s.CheckDataAtKey(key1, NoIndex, value1, details1);
      s.CheckCounts(4, 1, 0);

      Handle<Symbol> key2 = s.isolate->factory()->NewSymbol();
      Handle<Smi> value2 = handle(Smi::FromInt(123), s.isolate);
      PropertyDetails details2 =
          PropertyDetails(PropertyKind::kData, PropertyAttributes::DONT_DELETE,
                          PropertyCellType::kNoCell);

      s.CheckKeyAbsent(key2);
      s.Add(key2, value2, details2);
      s.CheckDataAtKey(key2, NoIndex, value2, details2);
      s.CheckCounts(4, 2, 0);
    });
  }

  MEMBER_TEST(SimpleUpdate) {
    TS::WithInitialCapacity(4, [](TS& s) {
      Handle<String> key1 = s.isolate->factory()->InternalizeUtf8String("foo");
      Handle<String> value1 =
          s.isolate->factory()->InternalizeUtf8String("bar");
      PropertyDetails details1 =
          PropertyDetails(PropertyKind::kData, PropertyAttributes::DONT_DELETE,
                          PropertyCellType::kNoCell);

      s.Add(key1, value1, details1);

      Handle<Symbol> key2 = s.isolate->factory()->NewSymbol();
      Handle<Smi> value2 = handle(Smi::FromInt(123), s.isolate);
      PropertyDetails details2 =
          PropertyDetails(PropertyKind::kData, PropertyAttributes::DONT_DELETE,
                          PropertyCellType::kNoCell);

      s.Add(key2, value2, details2);

      // Until here same operations as in Test "Add"

      Handle<Smi> value1_updated = handle(Smi::FromInt(456), s.isolate);
      Handle<String> value2_updated =
          s.isolate->factory()->InternalizeUtf8String("updated");
      PropertyDetails details1_updated = details2;
      PropertyDetails details2_updated = details1;

      s.UpdateByKey(key1, value1_updated, details1_updated);
      s.CheckDataAtKey(key1, NoIndex, value1_updated, details1_updated);
      s.CheckDataAtKey(key2, NoIndex, value2, details2);

      s.UpdateByKey(key2, value2_updated, details2_updated);
      s.CheckDataAtKey(key1, NoIndex, value1_updated, details1_updated);
      s.CheckDataAtKey(key2, NoIndex, value2_updated, details2_updated);
      s.CheckCounts(4, 2, 0);
    });
  }

  MEMBER_TEST(SimpleDelete) {
    TS::WithInitialCapacity(4, [](TS& s) {
      Handle<String> key1 = s.isolate->factory()->InternalizeUtf8String("foo");
      Handle<String> value1 =
          s.isolate->factory()->InternalizeUtf8String("bar");
      PropertyDetails details1 =
          PropertyDetails(PropertyKind::kData, PropertyAttributes::DONT_DELETE,
                          PropertyCellType::kNoCell);

      s.Add(key1, value1, details1);

      Handle<Symbol> key2 = s.isolate->factory()->NewSymbol();
      Handle<Smi> value2 = handle(Smi::FromInt(123), s.isolate);
      PropertyDetails details2 =
          PropertyDetails(PropertyKind::kData, PropertyAttributes::DONT_DELETE,
                          PropertyCellType::kNoCell);

      s.Add(key2, value2, details2);

      // Until here same operations as in Test "Add"

      s.DeleteByKey(key1);
      s.CheckKeyAbsent(key1);
      s.CheckDataAtKey(key2, NoIndex, value2, details2);
      s.CheckCounts(4, 1, 1);

      s.DeleteByKey(key2);
      s.CheckKeyAbsent(key1);
      s.CheckKeyAbsent(key2);
      s.CheckCounts(4, 0, 0);
    });
  }

  MEMBER_TEST(AddAtBoundaries) {
    TS::WithAllInterestingInitialCapacities([](TS& s) {
      // Add entries that land in the very first and last buckets of the hash
      // table.
      AddAtBoundaries(s, true);
    });
  }

  MEMBER_TEST(UpdateAtBoundaries) {
    TS::WithAllInterestingInitialCapacities([](TS& s) {
      // Like AddAtBoundaries, then update the values/property details of the
      // entries.
      AddAtBoundaries(s, false);

      int capacity = s.initial_capacity;
      DCHECK_GE(capacity, 4);

      std::vector<int> interesting_indices = s.boundary_indices(capacity);
      int count = 0;
      for (int index : interesting_indices) {
        std::string key = std::string("k") + std::to_string(index);
        std::string value = std::string("newv") + std::to_string(index);
        PropertyDetails details = s.distinct_property_details.at(
            s.distinct_property_details.size() - 1 - count++);
        s.UpdateByKey(Key{key, FakeH1{index}}, value, details);
      }
      count = 0;
      for (int index : interesting_indices) {
        std::string key = std::string("k") + std::to_string(index);
        std::string value = std::string("newv") + std::to_string(index);
        PropertyDetails details = s.distinct_property_details.at(
            s.distinct_property_details.size() - 1 - count++);
        s.CheckDataAtKey(Key{key, FakeH1{index}}, InternalIndex(index), value,
                         details);
      }
    });
  }

  // Like AddAtBoundaries, then delete each entry.
  MEMBER_TEST(DeleteAtBoundaries) {
    // Due to shrink-on-delete, we only create a new dictionary prior to each
    // deletion.
    int count = 4;
    for (int i = 0; i < count; ++i) {
      TS::WithAllInterestingInitialCapacities([&](TS& s) {
        std::vector<int> boundary_indices =
            TS::boundary_indices(s.initial_capacity);
        if (i >= static_cast<int>(boundary_indices.size())) return;

        int number_of_entries = static_cast<int>(boundary_indices.size());
        int entry_to_delete = boundary_indices[i];

        AddAtBoundaries(s, false);

        s.DeleteByKey(Key{"k" + std::to_string(entry_to_delete),
                          FakeH1{entry_to_delete}});
        s.CheckKeyAbsent(Key{"k" + std::to_string(entry_to_delete),
                             FakeH1{entry_to_delete}});

        int expected_capacity = number_of_entries - 1 < s.initial_capacity / 4
                                    ? s.initial_capacity / 2
                                    : s.initial_capacity;
        s.CheckCounts(expected_capacity, number_of_entries - 1);
      });
    }
  }

  MEMBER_TEST(OverwritePresentAtBoundaries) {
    TS::WithAllInterestingInitialCapacities([](TS& s) {
      // Like AddAtBoundaries, then add further entries with the same
      // H1 (= targeting same group).
      AddAtBoundaries(s, false);

      int capacity = s.initial_capacity;
      DCHECK_GE(capacity, 4);

      std::vector<int> interesting_indices = s.boundary_indices(capacity);

      std::vector<std::string> keys, values;
      std::vector<PropertyDetails> details;

      int count = 0;
      for (int index : interesting_indices) {
        std::string key = std::string("additional_k") + std::to_string(index);
        std::string value = std::string("additional_v") + std::to_string(index);

        // 12 is just some arbitrary offset into the property details list.
        PropertyDetails d = TS::distinct_property_details.at(12 + count++);
        keys.push_back(key);
        values.push_back(value);
        details.push_back(d);
        s.Add(Key{key, FakeH1{index}}, value, d);
      }

      count = 0;
      for (int index : interesting_indices) {
        std::string key = keys[count];
        std::string value = values[count];
        PropertyDetails d = details[count];
        // We don't know the indices where the new entries will land.
        s.CheckDataAtKey(Key{key, FakeH1{index}},
                         base::Optional<InternalIndex>(), value, d);
        count++;
      }

      // The entries added by AddAtBoundaries must also still be there, at their
      // original indices.
      count = 0;
      for (int index : interesting_indices) {
        std::string key = std::string("k") + std::to_string(index);
        std::string value = std::string("v") + std::to_string(index);
        PropertyDetails details = TS::distinct_property_details.at(count++);
        s.CheckDataAtKey(Key{key, FakeH1{index}}, InternalIndex(index), value,
                         details);
      }
    });
  }

  MEMBER_TEST(Empty) {
    TS::WithInitialCapacities({0}, [](TS& s) {
      std::string dummy_key = "dummy";
      s.CheckDataAtKey(Key{dummy_key}, InternalIndex::NotFound());
    });

    TS::WithInitialCapacities({0}, [](TS& s) {
      std::string key = "key_for_empty";
      std::string value = "value_for_empty";
      PropertyDetails d = PropertyDetails::Empty();

      s.Add(Key{key}, value, d);
      s.CheckDataAtKey(Key{key}, base::Optional<InternalIndex>(), value, d);
      // should be kInitialCapacity
      s.CheckCounts(4, 1, 0);
    });

    TS::WithInitialCapacity(0, [](TS& s) {
      // (comment causing linebreak)
      s.CheckEnumerationOrder({});
    });

    if (TS::IsRuntimeTest()) {
      TS::WithInitialCapacity(0, [](TS& s) {
        s.RehashInplace();
        s.CheckCounts(0, 0, 0);
        s.VerifyHeap();
      });

      TS::WithInitialCapacity(0, [](TS& s) {
        s.Shrink();
        s.CheckCounts(0, 0, 0);
        s.VerifyHeap();
      });
    }
  }

  MEMBER_TEST(Resize) {
    // We test that hash tables get resized/rehashed correctly: For all x
    // between 0 and |max_exponent| (defined below) we do the following, all
    // operating on a single table: We add 2^x entries to the table and then
    // delete every second of those new entries. We then check that the final
    // map contains the entries we expect.

    TS::WithInitialCapacity(0, [](TS& s) {
      // Should be at least 8 so that we capture the transition from 8 bit to 16
      // bit meta table entries:
      int max_exponent = 9;

      int details_size = static_cast<int>(TS::distinct_property_details.size());
      int added = 0;
      int deleted = 0;
      int offset = 0;
      for (int exponent = 0; exponent <= max_exponent; ++exponent) {
        int count = 1 << exponent;
        for (int i = 0; i < count; ++i) {
          std::string key = std::string("key") + std::to_string(offset + i);
          std::string value = std::string("value") + std::to_string(offset + i);

          PropertyDetails details =
              TS::distinct_property_details[(offset + i) % details_size];
          s.Add(Key{key}, value, details);
          ++added;
        }
        for (int i = 0; i < count; i += 2) {
          if (offset + i == 0) {
            continue;
          }
          std::string key = std::string("key") + std::to_string(offset + i);
          s.DeleteByKey(Key{key});
          ++deleted;
        }

        s.CheckCounts(NoInt, added - deleted, NoInt);
        offset += count;
      }

      // Some sany checks on the test itself:
      DCHECK_EQ((1 << (max_exponent + 1)) - 1, offset);
      DCHECK_EQ(offset, added);
      DCHECK_EQ(offset / 2, deleted);

      for (int i = 0; i < offset; i += 2) {
        std::string key = std::string("key") + std::to_string(i);
        std::string value = std::string("value") + std::to_string(i);

        PropertyDetails details =
            TS::distinct_property_details[i % details_size];

        s.CheckDataAtKey(Key{key}, base::Optional<InternalIndex>(), value,
                         details);
      }
      s.VerifyHeap();
    });
  }

  MEMBER_TEST(AtFullCapacity) {
    // We test that for those capacities that should allow utilizing the full
    // capacitiy before resizing  do indeed allow this. We trust
    // MaxUsableCapacity to tell us which capacities that are (e.g., 4 and 8),
    // because we test that function separately.

    std::vector<int> capacities_allowing_full_utilization;
    for (int c = SwissNameDictionary::kInitialCapacity;
         c <= static_cast<int>(SwissNameDictionary::kGroupWidth); c *= 2) {
      if (SwissNameDictionary::MaxUsableCapacity(c) == c) {
        capacities_allowing_full_utilization.push_back(c);
      }
    }
    DCHECK_IMPLIES(SwissNameDictionary::kGroupWidth == 16,
                   capacities_allowing_full_utilization.size() > 0);

    TS::WithInitialCapacities(capacities_allowing_full_utilization, [](TS& s) {
      for (int i = 0; i < s.initial_capacity; ++i) {
        std::string key = std::string("key") + std::to_string(i);
        s.Add(Key{key});
      }

      s.CheckCounts(s.initial_capacity, s.initial_capacity, 0);
      for (int i = 0; i < s.initial_capacity; ++i) {
        std::string key = std::string("key") + std::to_string(i);
        s.CheckHasKey(Key{key});
      }

      // Must make sure that the first |SwissNameDictionary::kGroupWidth|
      // entries of the ctrl table contain a kEmpty, so that an unsuccessful
      // search terminates. Therefore, search for a fake key whose H1 is 0,
      // making us start from ctrl table bucket 0.

      s.CheckKeyAbsent(Key{"non_existing_key", FakeH1{0}});
    });
  }

  MEMBER_TEST(EnumerationOrder) {
    TS::WithInitialCapacities({4, 8, 16, 256}, [](TS& s) {
      int i = 0;
      std::vector<std::string> expected_keys;
      for (; i < SwissNameDictionary::MaxUsableCapacity(s.initial_capacity);
           ++i) {
        std::string key = std::string("key") + std::to_string(i);
        expected_keys.push_back(key);
        s.Add(Key{key});
      }
      s.CheckEnumerationOrder(expected_keys);

      if (i >= 3) {
        std::string last_key = "key" + std::to_string(i - 1);
        s.DeleteByKey(Key{"key0"});
        s.DeleteByKey(Key{"key1"});
        s.DeleteByKey(Key{last_key});

        expected_keys.erase(
            std::remove(expected_keys.begin(), expected_keys.end(), "key0"),
            expected_keys.end());
        expected_keys.erase(
            std::remove(expected_keys.begin(), expected_keys.end(), "key1"),
            expected_keys.end());
        expected_keys.erase(
            std::remove(expected_keys.begin(), expected_keys.end(), last_key),
            expected_keys.end());
        DCHECK_EQ(expected_keys.size(), i - 3);
      }

      s.CheckEnumerationOrder(expected_keys);

      for (; i < 2 * SwissNameDictionary::MaxUsableCapacity(s.initial_capacity);
           ++i) {
        std::string key = std::string("key") + std::to_string(i);
        expected_keys.push_back(key);
        s.Add(Key{key});
      }
      s.CheckEnumerationOrder(expected_keys);
    });
  }

  MEMBER_TEST(SameH2) {
    TS::WithInitialCapacity(4, [](TS& s) {
      // Make sure that keys with same H2 don't get mixed up.

      s.Add(Key{"first_key", FakeH1{0}, FakeH2{42}}, "v1");
      s.Add(Key{"second_key", FakeH1{128}, FakeH2{42}}, "v2");

      s.CheckDataAtKey(Key{"first_key", FakeH1{0}, FakeH2{42}},
                       InternalIndex(0), "v1");
      s.CheckDataAtKey(Key{"second_key", FakeH1{128}, FakeH2{42}},
                       InternalIndex(1), "v2");
    });
  }

  // Check that we can delete a key and add it again.
  MEMBER_TEST(ReAddSameKey) {
    TS::WithInitialCapacity(4, [](TS& s) {
      s.Add(Key{"some_key"}, "some_value", TS::distinct_property_details[0]);
      s.DeleteByKey(Key{"some_key"});
      s.Add(Key{"some_key"}, "new_value", TS::distinct_property_details[1]);
      s.CheckDataAtKey(Key{"some_key"}, NoIndex, "new_value",
                       TS::distinct_property_details[1]);
    });
  }

  MEMBER_TEST(BeyondInitialGroup) {
    TS::WithInitialCapacity(128, [](TS& s) {
      // Make sure that we continue probing if there is no match in the first
      // group.

      int h1 = 33;     // Arbitrarily chosen.
      int count = 37;  // Will always lead to more than 2 groups being filled.

      for (int i = 0; i < count; ++i) {
        std::string key = std::string("key") + std::to_string(i);
        std::string value = std::string("value") + std::to_string(i);

        s.Add(Key{key, FakeH1{h1}}, value);
      }

      s.CheckDataAtKey(Key{"key36", FakeH1{h1}}, NoIndex, "value36");

      // Deleting something shouldn't disturb further additions.
      s.DeleteByKey(Key{"key14", FakeH1{h1}});
      s.DeleteByKey(Key{"key15", FakeH1{h1}});
      s.DeleteByKey(Key{"key16", FakeH1{h1}});
      s.DeleteByKey(Key{"key17", FakeH1{h1}});

      s.Add(Key{"key37", FakeH1{h1}}, "value37");
      s.CheckDataAtKey(Key{"key37", FakeH1{h1}}, NoIndex, "value37");
    });
  }

  MEMBER_TEST(WrapAround) {
    int width = static_cast<int>(SwissNameDictionary::kGroupWidth);
    for (int offset_from_end = 0; offset_from_end < width; ++offset_from_end) {
      TS::WithAllInterestingInitialCapacities([width, offset_from_end](TS& s) {
        int capacity = s.initial_capacity;
        int index = capacity - offset_from_end;
        int filler_entries =
            std::min(width, SwissNameDictionary::MaxUsableCapacity(capacity)) -
            1;

        if (index < 0 ||
            // No wraparound in this case:
            index + filler_entries < capacity)
          return;

        // Starting at bucket |index|,  add a sequence of a |kGroupWitdth| - 1
        // (if table can take that many) dummy entries in a single collision
        // chain.
        for (int f = 0; f < filler_entries; ++f) {
          std::string key = std::string("filler") + std::to_string(f);
          s.Add(Key{key, FakeH1{index}});
        }

        // ... then add a final key which (unless table too small) will end up
        // in the last bucket belonging to the group started at |index|.
        // Check that we can indeed find it.
        std::string final_key = std::string("final_key");
        s.Add(Key{final_key, FakeH1{index}});
        s.CheckDataAtKey(Key{final_key, FakeH1{index}},
                         InternalIndex(filler_entries - offset_from_end));

        // Now delete the dummy entries in between and make sure that this
        // doesn't break anything.
        for (int f = 0; f < filler_entries; ++f) {
          std::string key = std::string("filler") + std::to_string(f);
          s.DeleteByKey(Key{key, FakeH1{index}});
        }

        s.CheckHasKey(Key{final_key, FakeH1{index}});
      });
    }
  }

  MEMBER_TEST(RehashInplace) {
    if (TS::IsRuntimeTest()) {
      TS::WithAllInterestingInitialCapacities([](TS& s) {
        if (s.initial_capacity <= 8) {
          // Add 3 elements, which will not cause a resize. Then delete the
          // first key before rehasing.

          AddMultiple(s, 3);
          s.DeleteByKey(Key{"key0"});

          // We shouldn't have done a resize on deletion or addition:
          s.CheckCounts(s.initial_capacity, 2, 1);

          s.RehashInplace();

          s.CheckDataAtKey(Key{"key1"}, NoIndex, "value1");
          s.CheckDataAtKey(Key{"key2"}, NoIndex, "value2");
          s.CheckEnumerationOrder({"key1", "key2"});
        } else {
          int count =
              SwissNameDictionary::MaxUsableCapacity(s.initial_capacity) - 5;
          AddMultiple(s, count);

          s.DeleteByKey(Key{"key1"});
          s.DeleteByKey(Key{"key2"});
          s.DeleteByKey(Key{std::string("key") + std::to_string(count - 1)});

          // We shouldn't have done a resize on deletion or addition:
          s.CheckCounts(s.initial_capacity, count - 3, 3);

          s.RehashInplace();

          std::vector<std::string> expected_enum_order;
          for (int i = 0; i < count; ++i) {
            if (i == 1 || i == 2 || i == count - 1) {
              // These are the keys we deleted.
              continue;
            }

            std::string key = std::string("key") + std::to_string(i);
            PropertyDetails d =
                TS::distinct_property_details[i % TS::distinct_property_details
                                                      .size()];
            s.CheckDataAtKey(Key{key}, NoIndex,
                             std::string("value") + std::to_string(i), d);

            expected_enum_order.push_back(key);
          }

          s.CheckEnumerationOrder(expected_enum_order);
        }
      });
    }
  }

  MEMBER_TEST(Shrink) {
    // FIXME: make this a non-runtime test if we decide to implement a CSA
    // version of Shrink.
    if (TS::IsRuntimeTest()) {
      TS::WithInitialCapacity(32, [&](TS& s) {
        // Filling less than a forth of the table:
        int count = 4;

        AddMultiple(s, count);

        s.Shrink();

        CheckMultiple(s, count, "key", "value", 0, false);

        // Shrink doesn't shrink to fit, but only halves the capacity.
        int expected_capacity = s.initial_capacity / 2;
        s.CheckCounts(expected_capacity, 4, 0);

        s.CheckEnumerationOrder({"key0", "key1", "key2", "key3"});
        s.VerifyHeap();
      });
    }
  }

  MEMBER_TEST(ShrinkToInitial) {
    // When shrinking, we never go below SwissNameDictionary::kInitialCapacity.
    // FIXME: make this a non-runtime test if we decide to implement a CSA
    // version of Shrink.
    if (TS::IsRuntimeTest()) {
      TS::WithInitialCapacity(8, [&](TS& s) {
        s.Shrink();

        s.CheckCounts(SwissNameDictionary::kInitialCapacity, 0, 0);
      });
    }
  }

  MEMBER_TEST(ShrinkOnDelete) {
    TS::WithInitialCapacity(32, [](TS& s) {
      // Adds key0 ... key9:
      AddMultiple(s, 10);

      // We remove some entries. Each time less than a  forth of the table is
      // used by present entries, it's shrunk to half.

      s.DeleteByKey(Key{"key9"});
      s.DeleteByKey(Key{"key8"});

      s.CheckCounts(32, 8, 2);

      s.DeleteByKey(Key{"key7"});

      // Deleted count is 0 after rehash.
      s.CheckCounts(16, 7, 0);
    });
  }

  MEMBER_TEST(Copy) {
    TS::WithAllInterestingInitialCapacities([](TS& s) {
      int fill = std::min(
          256, SwissNameDictionary::MaxUsableCapacity(s.initial_capacity));
      AddMultiple(s, fill);

      // Creates a copy and compares it again the original. In order to check
      // copying of large dictionary, need to check before deletion due to
      // shrink-on-delete kicking in.
      s.CheckCopy();

      // Let's delete a bit.
      s.DeleteByKey(Key{"key0"});
      s.DeleteByKey(Key{"key1"});
      s.DeleteByKey(Key{std::string("key") + std::to_string(fill - 1)});

      s.CheckCopy();
    });
  }
};

}  // namespace test_swiss_hash_table
}  // namespace internal
}  // namespace v8

#endif  // V8_TEST_CCTEST_TEST_SWISS_HASH_TABLE_SHARED_TESTS_H_
