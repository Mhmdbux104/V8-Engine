// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_REDUCER_TRAITS_H_
#define V8_COMPILER_TURBOSHAFT_REDUCER_TRAITS_H_

#include <limits>
#include <type_traits>

namespace v8::internal::compiler::turboshaft {

template <class Assembler, bool has_gvn, template <class> class... Reducers>
class ReducerStack;

template <typename Next>
class GenericReducerBase;
template <typename Next>
class EmitProjectionReducer;
template <typename Next>
class TSReducerBase;

// is_same_reducer compares two reducers.
template <template <typename> typename T, template <typename> typename U>
struct is_same_reducer : public std::bool_constant<false> {};

template <typename T, template <typename> typename R>
struct is_instantiated_reducer : public std::bool_constant<false> {};

template <template <typename> typename R, typename U>
struct is_instantiated_reducer<R<U>, R> : public std::bool_constant<true> {};

template <template <typename> typename Reducer>
struct is_same_reducer<Reducer, Reducer> : public std::bool_constant<true> {};

template <template <typename> typename...>
struct reducer_list {};
// Converts a ReducerStack {Next} to a reducer_list<>;
template <typename Next>
struct reducer_stack_to_list;
template <typename A, bool has_gvn, template <typename> typename... Reducers>
struct reducer_stack_to_list<ReducerStack<A, has_gvn, Reducers...>> {
  using type = reducer_list<Reducers...>;
};

// Get the length of a reducer_list<> {RL}.
template <typename RL>
struct reducer_list_length;
template <template <typename> typename... Reducers>
struct reducer_list_length<reducer_list<Reducers...>>
    : public std::integral_constant<size_t, sizeof...(Reducers)> {};

// Checks if a reducer_list<> {RL} contains reducer {R}.
template <typename RL, template <typename> typename R>
struct reducer_list_contains;
template <template <typename> typename R, template <typename> typename Head,
          template <typename> typename... Tail>
struct reducer_list_contains<reducer_list<Head, Tail...>, R> {
  static constexpr bool value =
      is_same_reducer<Head, R>::value ||
      reducer_list_contains<reducer_list<Tail...>, R>::value;
};
template <template <typename> typename R>
struct reducer_list_contains<reducer_list<>, R>
    : public std::bool_constant<false> {};

// Checks if a reducer_list<> {RL} starts with reducer {R}.
template <typename RL, template <typename> typename R>
struct reducer_list_starts_with;
template <template <typename> typename R, template <typename> typename Head,
          template <typename> typename... Tail>
struct reducer_list_starts_with<reducer_list<Head, Tail...>, R>
    : public std::bool_constant<is_same_reducer<Head, R>::value> {};
template <template <typename> typename R>
struct reducer_list_starts_with<reducer_list<>, R>
    : public std::bool_constant<false> {};

namespace detail {
template <size_t I, size_t Otherwise, template <typename> typename R,
          typename RL>
struct reducer_list_index_of;

template <size_t I, size_t Otherwise, template <typename> typename R,
          template <typename> typename Head,
          template <typename> typename... Tail>
struct reducer_list_index_of<I, Otherwise, R, reducer_list<Head, Tail...>>
    : public reducer_list_index_of<I + 1, Otherwise, R, reducer_list<Tail...>> {
};

template <size_t I, size_t Otherwise, template <typename> typename R,
          template <typename> typename... Tail>
struct reducer_list_index_of<I, Otherwise, R, reducer_list<R, Tail...>>
    : public std::integral_constant<size_t, I> {};

template <size_t I, size_t Otherwise, template <typename> typename R>
struct reducer_list_index_of<I, Otherwise, R, reducer_list<>>
    : public std::integral_constant<size_t, Otherwise> {};

template <size_t I, template <typename> typename R, typename Before,
          typename After>
struct reducer_list_insert_at;

template <size_t I, template <typename> typename R,
          template <typename> typename... Before,
          template <typename> typename Head,
          template <typename> typename... Tail>
struct reducer_list_insert_at<I, R, reducer_list<Before...>,
                              reducer_list<Head, Tail...>>
    : reducer_list_insert_at<I - 1, R, reducer_list<Before..., Head>,
                             reducer_list<Tail...>> {};

template <size_t I, template <typename> typename R,
          template <typename> typename... Before>
struct reducer_list_insert_at<I, R, reducer_list<Before...>, reducer_list<>> {
  using type = reducer_list<Before..., R>;
};

template <
    template <typename> typename R, template <typename> typename... Before,
    template <typename> typename Head, template <typename> typename... Tail>
struct reducer_list_insert_at<0, R, reducer_list<Before...>,
                              reducer_list<Head, Tail...>> {
  using type = reducer_list<Before..., R, Head, Tail...>;
};

template <template <template <typename> typename, typename> typename F,
          typename T, typename RL>
struct reducer_list_fold_right;

template <template <template <typename> typename, typename> typename F,
          typename T, template <typename> typename Head,
          template <typename> typename... Tail>
struct reducer_list_fold_right<F, T, reducer_list<Head, Tail...>> {
  using type = F<Head, typename reducer_list_fold_right<
                           F, T, reducer_list<Tail...>>::type>::type;
};

template <template <template <typename> typename, typename> typename F,
          typename T>
struct reducer_list_fold_right<F, T, reducer_list<>> {
  using type = T;
};
}  // namespace detail

// Get the index of {R} in the reducer_list<> {RL} or {Otherwise} if it is not
// in the list.
template <typename RL, template <typename> typename R,
          size_t Otherwise = std::numeric_limits<size_t>::max()>
struct reducer_list_index_of
    : public detail::reducer_list_index_of<0, Otherwise, R, RL> {};

// Inserts reducer {R} into reducer_list<> {RL} at index {I}. If I >= length of
// {RL}, then {R} is appended.
template <typename RL, size_t I, template <typename> typename R>
struct reducer_list_insert_at
    : public detail::reducer_list_insert_at<I, R, reducer_list<>, RL> {};

// FIXME: Comment
template <template <template <typename> typename, typename> typename F,
          typename RL, typename T>
struct reducer_list_fold_right
    : public detail::reducer_list_fold_right<F, T, RL> {};

// Check if the {Next} ReducerStack contains {Reducer}.
template <typename Next, template <typename> typename Reducer>
struct next_contains_reducer : public std::bool_constant<false> {};

template <template <typename> typename R, typename T,
          template <typename> typename Reducer>
struct next_contains_reducer<R<T>, Reducer> {
  static constexpr bool value = is_same_reducer<R, Reducer>::value ||
                                next_contains_reducer<T, Reducer>::value;
};
// struct next_contains_reducer {
//   using list = typename reducer_stack_to_list<Next>::type;
//   static constexpr bool value = reducer_list_contains<list, Reducer>::value;
// };

// Check if in the {Next} ReducerStack, any of {Reducer} comes next.
template <typename Next, template <typename> typename... Reducer>
struct next_reducer_is {
  static constexpr bool value =
      (is_instantiated_reducer<Next, Reducer>::value || ...);
  //  using list = typename reducer_stack_to_list<Next>::type;
  //  static constexpr bool value =
  //      (reducer_list_starts_with<list, Reducer>::value || ...);
};

// TODO(dmercadier): EmitProjectionReducer is not always the bottom of the stack
// because it could be succeeded by a ValueNumberingReducer. We should take this
// into account in next_is_bottom_of_assembler_stack.
template <typename Next>
struct next_is_bottom_of_assembler_stack
    : public next_reducer_is<Next, GenericReducerBase, EmitProjectionReducer,
                             TSReducerBase> {};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_REDUCER_TRAITS_H_
