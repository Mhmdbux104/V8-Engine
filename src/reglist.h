// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGLIST_H_
#define V8_REGLIST_H_

#include <cstdint>

#include "src/base/bits.h"

namespace v8 {
namespace internal {

// Register configurations.
#if V8_TARGET_ARCH_ARM64
typedef uint64_t RegList;
#else
typedef uint32_t RegList;
#endif

// Get the number of registers in a given register list.
constexpr int NumRegs(RegList list) {
  return base::bits::CountPopulation(list);
}

namespace detail {
template <typename... RegList>
struct CombineRegListsHelper {};

template <typename List>
struct CombineRegListsHelper<List> {
  static constexpr RegList combine(RegList list) { return list; }
};

template <typename List0, typename List1, typename... MoreLists>
struct CombineRegListsHelper<List0, List1, MoreLists...> {
  static constexpr RegList combine(RegList list0, RegList list1,
                                   MoreLists... more_lists) {
    return CombineRegListsHelper<List0, MoreLists...>::combine(list0 | list1,
                                                               more_lists...);
  }
};
}  // namespace detail

// Combine two RegLists by building the union of the contained registers.
template <typename... RegLists>
constexpr RegList CombineRegLists(RegLists... lists) {
  return detail::CombineRegListsHelper<RegLists...>::combine(lists...);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_REGLIST_H_
