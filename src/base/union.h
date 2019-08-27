// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_UNION_H_
#define V8_BASE_UNION_H_

#include <type_traits>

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
// becomes equivalent to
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
//
template <typename BaseType, typename... Types>
class Union;

namespace impl {

// Helper class recursively implementing per-type behaviour for Unions. We don't
// define Union recursively so that certain operations, such as sub-Union
// constructors, are only defined for the full type list, not partial type
// lists.
template <typename BaseType, typename... Types>
class UnionImpl;

// Bottom UnionImpl, at this point we can finally become a subtype of Base.
template <typename BaseType>
class UnionImpl<BaseType> : public BaseType {
 public:
  // Construct union from a BaseType object.
  explicit UnionImpl(BaseType x) : BaseType(x) {}
};

// Inductive UnionImpl, definining construction from a type.
template <typename BaseType, typename T, typename... Ts>
class UnionImpl<BaseType, T, Ts...> : public UnionImpl<BaseType, Ts...> {
  using NextUnionImpl = UnionImpl<BaseType, Ts...>;

 public:
  static_assert(std::is_convertible<T*, BaseType*>::value,
                "Union's types must be subtypes of BaseType");
  static_assert(
      sizeof(BaseType) == sizeof(T),
      "Union's types must be the same size as BaseType to avoid truncation");

  // Import constructors for Ts... from NextUnionImpl
  using NextUnionImpl::NextUnionImpl;

  // Allow implicitly constructing union from T.
  UnionImpl(T x)  // NOLINT
      : NextUnionImpl(x) {}
};

// Inductive UnionImpl, flattening a Union passed as a type.
template <typename BaseType, typename... Types, typename OtherBaseType,
          typename... OtherTypes>
class UnionImpl<BaseType, Union<OtherBaseType, OtherTypes...>, Types...>
    : public UnionImpl<BaseType, OtherTypes..., Types...> {
  using FlattenedUnionImpl = UnionImpl<BaseType, OtherTypes..., Types...>;

 public:
  static_assert(std::is_convertible<OtherBaseType*, BaseType*>::value,
                "Other Union's BaseType must be convertible to BaseType");

  // Import constructors for all types from FlattenedUnionImpl
  using FlattenedUnionImpl::FlattenedUnionImpl;
};

}  // namespace impl

template <typename BaseType, typename... Types>
class Union : public impl::UnionImpl<BaseType, Types...> {
  using Impl = impl::UnionImpl<BaseType, Types...>;

 public:
  // Import constructors for Types... from Impl
  using Impl::Impl;

  // Allow implicitly constructing Union from another Union, all of whose types
  // are convertible to this union's types.
  template <typename OtherBaseType, typename... OtherTypes,
            typename = typename std::enable_if<
                std::is_convertible<OtherBaseType, BaseType>::value &&
                    base::conjunction<base::is_convertible_in_list<
                        OtherTypes, Types...>::value...>::value,
                void>::type>
  Union(Union<OtherBaseType, OtherTypes...> x)  // NOLINT
      : Impl(x) {}

  // Allow explicitly converting union to any U compatible with one of Types.
  template <typename U,
            typename = typename std::enable_if<
                base::is_convertible_from_list<U, Types...>::value, void>::type>
  explicit operator U() const {
    return *static_cast<const U*>(static_cast<const BaseType*>(this));
  }

  // Helper for extending a Union to include new types.
  template <typename... NewTypes>
  using Extend = Union<BaseType, NewTypes..., Types...>;
};

}  // namespace base
}  // namespace v8

#endif  // V8_BASE_UNION_H_
