// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <array>
#include <memory>

namespace v8 {
namespace base {

// TODO(clemensh): Replace by std::index_sequence once we can use C++14.
template <size_t... Indexes>
struct index_sequence {};

template <typename T1, typename T2>
struct merge_index_sequences : public std::false_type {};

template <size_t... Indexes1, size_t... Indexes2>
struct merge_index_sequences<index_sequence<Indexes1...>,
                             index_sequence<Indexes2...>> {
  using seq = index_sequence<Indexes1..., Indexes2...>;
};

namespace detail {

// Reduce recursive instantiation depth by merging the lower half and the upper
// half. Instantiation depth is logarithm of the length of the sequence.
template <size_t Start, size_t Len>
struct make_index_sequence_helper {
  using seq = typename merge_index_sequences<
      typename make_index_sequence_helper<Start, Len / 2>::seq,
      typename make_index_sequence_helper<Start + Len / 2,
                                          Len - Len / 2>::seq>::seq;
};

template <size_t Start>
struct make_index_sequence_helper<Start, 0> {
  using seq = index_sequence<>;
};

template <size_t Start>
struct make_index_sequence_helper<Start, 1> {
  using seq = index_sequence<Start>;
};

}  // namespace detail

template <size_t N>
using make_index_sequence =
    typename detail::make_index_sequence_helper<0, N>::seq;

// base::make_array: Create an array of fixed length, initialized by a function.
// The content of the array is created by calling the function each index in the
// passed index sequence.
// Example usage to create the array {8, 2, 6}:
//   std::array<int, 3> arr = base::make_array<>(
//       [](std::size_t i) { return static_cast<int>(2 * i); },
//       base::index_sequence<4, 1, 3>{});
// The resulting array will be constexpr if the passed function is constexpr.
template <class Function, size_t... Indexes>
constexpr auto make_array(Function f, index_sequence<Indexes...> indexes)
    -> std::array<decltype(f(std::size_t{0})), sizeof...(Indexes)> {
  return {{f(Indexes)...}};
}

// base::make_array: Create an array of fixed length, initialized by a function.
// The content of the array is created by calling the function with 0 .. Size-1.
// Example usage to create the array {0, 2, 4}:
//   std::array<int, 3> arr = base::make_array<3>(
//       [](std::size_t i) { return static_cast<int>(2 * i); });
// The resulting array will be constexpr if the passed function is constexpr.
template <std::size_t Size, class Function>
constexpr auto make_array(Function f)
    -> std::array<decltype(f(std::size_t{0})), Size> {
  return make_array(f, make_index_sequence<Size>{});
}

// base::make_unique<T>: Construct an object of type T and wrap it in a
// std::unique_ptr.
// Replacement for C++14's std::make_unique.
template <typename T, typename... Args>
std::unique_ptr<T> make_unique(Args&&... args) {
  return std::unique_ptr<T>(new T(std::forward<Args>(args)...));
}

}  // namespace base
}  // namespace v8
