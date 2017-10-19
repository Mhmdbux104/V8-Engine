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
// Note: It would be nicer to implement this using a generic fold function,
// but gcc 4.7 - 4.9 has a bug which does not allow to pass a constexpr function
// as a parameter (it becomes non-constexpr, see
// https://gcc.gnu.org/bugzilla/show_bug.cgi?id=52892). Thus fall back to this
// separate implementation.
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

// Combine several RegLists by building the union of the contained registers.
template <typename... RegLists>
constexpr RegList CombineRegLists(RegLists... lists) {
  return detail::CombineRegListsHelper<RegLists...>::combine(lists...);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_REGLIST_H_
