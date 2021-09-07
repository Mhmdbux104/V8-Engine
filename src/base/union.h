// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_UNION_H_
#define V8_BASE_UNION_H_

#include <type_traits>

#include "src/base/compiler-specific.h"
#include "src/base/template-utils.h"

namespace v8 {
namespace base {

// A Union class represents a typeunion of the given |Types|, all of which are
// subclasses of a given |BaseType|.
//
// A union of types behaves semantically as if it were a superclass of each
// type, and a subclass of BaseType:
//
//   * You can implicitly convert from each type to a union containing it
//   * You can explicitly cast a union to any of its types.
//   * You can implicitly cast a union to any type which covers all of its
//     types (e.g. Union<Object, String, HeapNumber> to HeapObject).
//
// Effectively, it acts like multiple inheritance, allowing inheritance to be a
// DAG rather than a tree; for
//
//     class Base { int field; };
//     class A : Base {};
//     class B : Base {};
//     class C : B {};
//
// Union<Base,A,C> behaves like
//
//     class Base { int field; };
//     class Union<Base,A,B> : Base {};
//     class A : Base, Union<Base,A,C> {};
//     class B : Base {};
//     class C : B, Union<Base,A,C> {};
//
// except solving the diamond problem by aliasing A and C rather than
// duplicating Base or using virtual inheritance. In particular, this aliasing
// means that the Types of the Union have to be the same size.
//
// Unions can be extended with the Union::Extend helper. Also Unions can contain
// other Unions -- they effectively flatten them out. Thus,
//
//     Union<Base,A,Union<Base,B,C>>
//
// becomes (almost) equivalent to
//
//     Union<Base,A,B,C>
//
// Unions are partially ordered in the type hierarchy, as a product order over
// its types -- specifically, if each type in Union A  is implicitly convertible
// to a type in Union B, then Union A is also implicitly convertible to Union B.
//
// CAVEATS:
//   * Union<Base,A,B> union; static_cast<A*>(&union) doesn't work, since
//     static_cast of pointers requires real inheritance.
//   * Similarly, std::is_base_of<Union<Base,A,B>, A>::value is false, so one
//     has to use std::is_assignable (for implicit coversions to Union) or
//     std::is_constructible (for explicit conversions from Union).
//   * Ideally we would infer the BaseType, but there is no way in C++17 or
//     earlier to get the base class(es) of a type. Maybe one day we'll have
//     compile-time reflection and can re-evaluate.
template <typename BaseType, typename... Types>
class Union;

template <typename T>
struct is_union : std::false_type {};
template <typename BaseType, typename... Types>
struct is_union<Union<BaseType, Types...>> : std::true_type {};

template <typename T, typename U>
struct is_subset_of_union : std::false_type {};
template <typename T, typename BaseType, typename... Types>
struct is_subset_of_union<T, Union<BaseType, Types...>>
    : base::disjunction<std::is_same<T, Types>...> {};
template <typename BaseType, typename... Types, typename U>
struct is_subset_of_union<Union<BaseType, Types...>, U>
    : base::conjunction<is_subset_of_union<Types, U>...> {};

namespace impl {

// Helper class recursively implementing per-type behaviour for Unions. We don't
// define Union recursively so that certain operations, such as sub-Union
// constructors, are only defined for the full type list, not partial type
// lists.
template <typename BaseType, typename... Types>
class UnionImpl;

// Helper class for figuring out what the next UnionImpl recursion should be.
// Used for flattening out Unions without introducing an intermediate class.
template <typename BaseType, typename... Types>
struct NextUnionImpl {
  using type = UnionImpl<BaseType, Types...>;
};
template <typename BaseType, typename... Types, typename OtherBaseType,
          typename... OtherTypes>
struct NextUnionImpl<BaseType, Union<OtherBaseType, OtherTypes...>, Types...> {
  // Ignore OtherBaseType, we can simply check whether the types in OtherTypes
  // match BaseType.
  using type = UnionImpl<BaseType, OtherTypes..., Types...>;
};

// Bottom UnionImpl, at this point we can finally become a subtype of Base.
template <typename BaseType>
class UnionImpl<BaseType> : public BaseType {
 public:
  // Construct union from a BaseType object.
  explicit UnionImpl(BaseType&& x) V8_NOEXCEPT : BaseType(std::move(x)) {}
  explicit UnionImpl(const BaseType& x) V8_NOEXCEPT : BaseType(x) {}

 protected:
  using BaseType::BaseType;
};

// Inductive UnionImpl, definining construction from a type.
template <typename BaseType, typename T, typename... Ts>
class UnionImpl<BaseType, T, Ts...>
    : public NextUnionImpl<BaseType, Ts...>::type {
  using NextUnionImpl = typename NextUnionImpl<BaseType, Ts...>::type;

 public:
  static_assert(std::is_convertible<T*, BaseType*>::value,
                "Union's types must be subtypes of BaseType");
  static_assert(!is_union<T>::value,
                "Union's types must be not be unions themselves");
  static_assert(!is_union<BaseType>::value,
                "Union's base must be not be a union");
  static_assert(
      sizeof(BaseType) == sizeof(T),
      "Union's types must be the same size as BaseType to avoid truncation");

  // Import constructors for Ts... from NextUnionImpl
  using NextUnionImpl::NextUnionImpl;

  // Allow implicitly constructing union from T.
  UnionImpl(T&& x) V8_NOEXCEPT : NextUnionImpl(std::move(x)) {}  // NOLINT
  UnionImpl(const T& x) V8_NOEXCEPT : NextUnionImpl(x) {}        // NOLINT

  // Allow explicitly converting union to T.
  explicit operator T() const {
    return *static_cast<const T*>(static_cast<const BaseType*>(this));
  }
  explicit operator T() {
    return *static_cast<T*>(static_cast<BaseType*>(this));
  }
};

}  // namespace impl

template <typename BaseType, typename... Types>
class Union : public impl::NextUnionImpl<BaseType, Types...>::type {
  using Impl = typename impl::NextUnionImpl<BaseType, Types...>::type;

 public:
  // Import constructors for Types... from Impl
  using Impl::Impl;

  // Allow implicitly converting union to any U compatible with all of Types.
  template <typename U, typename = typename std::enable_if<base::conjunction<
                            std::is_convertible<Types, U>...>::value>::type>
  // NOLINTNEXTLINE
  operator U() const {
    return *static_cast<const U*>(static_cast<const BaseType*>(this));
  }
  template <typename U, typename = typename std::enable_if<base::conjunction<
                            std::is_convertible<Types, U>...>::value>::type>
  // NOLINTNEXTLINE
  operator U() {
    return *static_cast<U*>(static_cast<BaseType*>(this));
  }

  // Helper for extending a Union to include new types with the same base.
  template <typename... NewTypes>
  using Extend = Union<BaseType, NewTypes..., Types...>;
};

}  // namespace base
}  // namespace v8

#endif  // V8_BASE_UNION_H_
