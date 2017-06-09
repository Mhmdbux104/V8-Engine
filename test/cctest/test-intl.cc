// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/builtins/builtins-intl.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {

// This operator overloading enables CHECK_EQ to be used with
// std::vector<IcuPartRegion>
bool operator==(const IdAndRegion& lhs, const IdAndRegion& rhs) {
  return memcmp(&lhs, &rhs, sizeof(lhs)) == 0;
}
template <typename _CharT, typename _Traits, typename T>
std::basic_ostream<_CharT, _Traits>& operator<<(
    std::basic_ostream<_CharT, _Traits>& self, const std::vector<T>& v) {
  self << "[";
  for (auto it = v.begin(); it < v.end();) {
    self << *it;
    it++;
    if (it < v.end()) self << ", ";
  }
  return self << "]";
}
template <typename _CharT, typename _Traits>
std::basic_ostream<_CharT, _Traits>& operator<<(
    std::basic_ostream<_CharT, _Traits>& self, const IdAndRegion& part) {
  return self << "{" << part.field_id << "," << part.begin_pos << ","
              << part.end_pos << "}";
}

void test_flatten_regions_to_parts(
    const std::vector<IdAndRegion>& regions,
    const std::vector<IdAndRegion>& expected_parts) {
  std::vector<IdAndRegion> parts;
  std::vector<IdAndRegion> mutable_regions = regions;
  test_hook_flatten_regions_to_parts(&mutable_regions, &parts);
  CHECK_EQ(expected_parts, parts);
}

TEST(FlattenRegionsToParts) {
  test_flatten_regions_to_parts(
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = -1, .begin_pos = 0, .end_pos = 10,
          },
          IdAndRegion{
              .field_id = 1, .begin_pos = 2, .end_pos = 8,
          },
          IdAndRegion{
              .field_id = 2, .begin_pos = 2, .end_pos = 4,
          },
          IdAndRegion{
              .field_id = 3, .begin_pos = 6, .end_pos = 8,
          },
      },
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = -1, .begin_pos = 0, .end_pos = 2,
          },
          IdAndRegion{
              .field_id = 2, .begin_pos = 2, .end_pos = 4,
          },
          IdAndRegion{
              .field_id = 1, .begin_pos = 4, .end_pos = 6,
          },
          IdAndRegion{
              .field_id = 3, .begin_pos = 6, .end_pos = 8,
          },
          IdAndRegion{
              .field_id = -1, .begin_pos = 8, .end_pos = 10,
          },
      });
  test_flatten_regions_to_parts(
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = 0, .begin_pos = 0, .end_pos = 1,
          },
      },
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = 0, .begin_pos = 0, .end_pos = 1,
          },
      });
  test_flatten_regions_to_parts(
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = -1, .begin_pos = 0, .end_pos = 1,
          },
          IdAndRegion{
              .field_id = 0, .begin_pos = 0, .end_pos = 1,
          },
      },
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = 0, .begin_pos = 0, .end_pos = 1,
          },
      });
  test_flatten_regions_to_parts(
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = 0, .begin_pos = 0, .end_pos = 1,
          },
          IdAndRegion{
              .field_id = -1, .begin_pos = 0, .end_pos = 1,
          },
      },
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = 0, .begin_pos = 0, .end_pos = 1,
          },
      });
  test_flatten_regions_to_parts(
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = -1, .begin_pos = 0, .end_pos = 10,
          },
          IdAndRegion{
              .field_id = 1, .begin_pos = 0, .end_pos = 1,
          },
          IdAndRegion{
              .field_id = 2, .begin_pos = 0, .end_pos = 2,
          },
          IdAndRegion{
              .field_id = 3, .begin_pos = 0, .end_pos = 3,
          },
          IdAndRegion{
              .field_id = 4, .begin_pos = 0, .end_pos = 4,
          },
          IdAndRegion{
              .field_id = 5, .begin_pos = 0, .end_pos = 5,
          },
          IdAndRegion{
              .field_id = 15, .begin_pos = 5, .end_pos = 10,
          },
          IdAndRegion{
              .field_id = 16, .begin_pos = 6, .end_pos = 10,
          },
          IdAndRegion{
              .field_id = 17, .begin_pos = 7, .end_pos = 10,
          },
          IdAndRegion{
              .field_id = 18, .begin_pos = 8, .end_pos = 10,
          },
          IdAndRegion{
              .field_id = 19, .begin_pos = 9, .end_pos = 10,
          },
      },
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = 1, .begin_pos = 0, .end_pos = 1,
          },
          IdAndRegion{
              .field_id = 2, .begin_pos = 1, .end_pos = 2,
          },
          IdAndRegion{
              .field_id = 3, .begin_pos = 2, .end_pos = 3,
          },
          IdAndRegion{
              .field_id = 4, .begin_pos = 3, .end_pos = 4,
          },
          IdAndRegion{
              .field_id = 5, .begin_pos = 4, .end_pos = 5,
          },
          IdAndRegion{
              .field_id = 15, .begin_pos = 5, .end_pos = 6,
          },
          IdAndRegion{
              .field_id = 16, .begin_pos = 6, .end_pos = 7,
          },
          IdAndRegion{
              .field_id = 17, .begin_pos = 7, .end_pos = 8,
          },
          IdAndRegion{
              .field_id = 18, .begin_pos = 8, .end_pos = 9,
          },
          IdAndRegion{
              .field_id = 19, .begin_pos = 9, .end_pos = 10,
          },
      });

  //              :          4
  //              :      22 33    3
  //              :      11111   22
  // input regions:     0000000  111
  //              :     ------------
  // output parts:      0221340--231
  test_flatten_regions_to_parts(
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = -1, .begin_pos = 0, .end_pos = 12,
          },
          IdAndRegion{
              .field_id = 0, .begin_pos = 0, .end_pos = 7,
          },
          IdAndRegion{
              .field_id = 1, .begin_pos = 9, .end_pos = 12,
          },
          IdAndRegion{
              .field_id = 1, .begin_pos = 1, .end_pos = 6,
          },
          IdAndRegion{
              .field_id = 2, .begin_pos = 9, .end_pos = 11,
          },
          IdAndRegion{
              .field_id = 2, .begin_pos = 1, .end_pos = 3,
          },
          IdAndRegion{
              .field_id = 3, .begin_pos = 10, .end_pos = 11,
          },
          IdAndRegion{
              .field_id = 3, .begin_pos = 4, .end_pos = 6,
          },
          IdAndRegion{
              .field_id = 4, .begin_pos = 5, .end_pos = 6,
          },
      },
      std::vector<IdAndRegion>{
          IdAndRegion{
              .field_id = 0, .begin_pos = 0, .end_pos = 1,
          },
          IdAndRegion{
              .field_id = 2, .begin_pos = 1, .end_pos = 3,
          },
          IdAndRegion{
              .field_id = 1, .begin_pos = 3, .end_pos = 4,
          },
          IdAndRegion{
              .field_id = 3, .begin_pos = 4, .end_pos = 5,
          },
          IdAndRegion{
              .field_id = 4, .begin_pos = 5, .end_pos = 6,
          },
          IdAndRegion{
              .field_id = 0, .begin_pos = 6, .end_pos = 7,
          },
          IdAndRegion{
              .field_id = -1, .begin_pos = 7, .end_pos = 9,
          },
          IdAndRegion{
              .field_id = 2, .begin_pos = 9, .end_pos = 10,
          },
          IdAndRegion{
              .field_id = 3, .begin_pos = 10, .end_pos = 11,
          },
          IdAndRegion{
              .field_id = 1, .begin_pos = 11, .end_pos = 12,
          },
      });
}

}  // namespace internal
}  // namespace v8
