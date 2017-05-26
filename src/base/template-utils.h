// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <array>

namespace v8 {
namespace base {

namespace detail {

// TODO(clemensh): Use std::index_sequence once we have C++14 support.
template <class Function, int... N>
struct make_array_helper;

template <class Function, int... N>
struct make_array_helper<Function, 0, N...> {
  constexpr static auto make_array(Function f)
      -> std::array<decltype(f(std::size_t{0})), sizeof...(N) + 1> {
    return {{f(0), f(N)...}};
  }
};

template <class Function, int L, int... N>
struct make_array_helper<Function, L, N...>
    : make_array_helper<Function, L - 1, L, N...> {};

}  // namespace detail

template <int N, class Function>
constexpr auto make_array(Function f)
    -> std::array<decltype(f(std::size_t{0})), N> {
  static_assert(N > 0, "Can only create non-empty arrays");
  return detail::make_array_helper<Function, N - 1>::make_array(
      std::forward<Function>(f));
}

}  // namespace base
}  // namespace v8
