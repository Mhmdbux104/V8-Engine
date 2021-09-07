// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CODEGEN_TNODE_H_
#define V8_CODEGEN_TNODE_H_

#include <type_traits>

#include "src/base/template-utils.h"
#include "src/codegen/machine-type.h"
#include "src/objects/union.h"

namespace v8 {
namespace internal {

class HeapNumber;
class BigInt;
class Object;
class Smi;
class TaggedIndex;

namespace compiler {

class Node;

}  // namespace compiler

struct UntaggedT {};

struct IntegralT : UntaggedT {};

struct WordT : IntegralT {
  static const MachineRepresentation kMachineRepresentation =
      MachineType::PointerRepresentation();
};

struct RawPtrT : WordT {
  static constexpr MachineType kMachineType = MachineType::Pointer();
};

template <class To>
struct RawPtr : RawPtrT {};

struct Word32T : IntegralT {
  static const MachineRepresentation kMachineRepresentation =
      MachineRepresentation::kWord32;
};
struct Int32T : Word32T {
  static constexpr MachineType kMachineType = MachineType::Int32();
};
struct Uint32T : Word32T {
  static constexpr MachineType kMachineType = MachineType::Uint32();
};
struct Int16T : Int32T {
  static constexpr MachineType kMachineType = MachineType::Int16();
};
struct Uint16T : Uint32T, Int32T {
  static constexpr MachineType kMachineType = MachineType::Uint16();
};
struct Int8T : Int16T {
  static constexpr MachineType kMachineType = MachineType::Int8();
};
struct Uint8T : Uint16T, Int16T {
  static constexpr MachineType kMachineType = MachineType::Uint8();
};

struct Word64T : IntegralT {
  static const MachineRepresentation kMachineRepresentation =
      MachineRepresentation::kWord64;
};
struct Int64T : Word64T {
  static constexpr MachineType kMachineType = MachineType::Int64();
};
struct Uint64T : Word64T {
  static constexpr MachineType kMachineType = MachineType::Uint64();
};

struct IntPtrT : WordT {
  static constexpr MachineType kMachineType = MachineType::IntPtr();
};
struct UintPtrT : WordT {
  static constexpr MachineType kMachineType = MachineType::UintPtr();
};

struct ExternalPointerT : UntaggedT {
  static const MachineRepresentation kMachineRepresentation =
      MachineType::PointerRepresentation();
  static constexpr MachineType kMachineType = MachineType::Pointer();
};

struct Float32T : UntaggedT {
  static const MachineRepresentation kMachineRepresentation =
      MachineRepresentation::kFloat32;
  static constexpr MachineType kMachineType = MachineType::Float32();
};

struct Float64T : UntaggedT {
  static const MachineRepresentation kMachineRepresentation =
      MachineRepresentation::kFloat64;
  static constexpr MachineType kMachineType = MachineType::Float64();
};

#ifdef V8_COMPRESS_POINTERS
using TaggedT = Int32T;
#else
using TaggedT = IntPtrT;
#endif

// Result of a comparison operation.
struct BoolT : Word32T {};

// Value type of a Turbofan node with two results.
template <class T1, class T2>
struct PairT {};

struct Simd128T : UntaggedT {
  static const MachineRepresentation kMachineRepresentation =
      MachineRepresentation::kSimd128;
  static constexpr MachineType kMachineType = MachineType::Simd128();
};

struct I8x16T : Simd128T {};
struct I16x8T : Simd128T {};
struct I32x2T : Simd128T {};

// is_subtype<T,U> is true when U is a base of T, or when T is implicitly
// convertible to U.
//
// It is implemented with base::disjunction to avoid instantiating
// std::is_convertible<T,U> when std::is_base_of<U,T> is already true -- this
// allows it to be used with forward declarations of T as long as they are a
// base of U.
template <class T, class U>
struct is_subtype : base::disjunction<std::is_base_of<U, T>,
                                      std::is_convertible<T, U>>::type {};

template <class T>
struct is_subtype<T, T> : std::true_type {};

// Special case MaybeObject -- in C++ we require explicit conversions from
// Objects to MaybeObjects, but in CSA we allow this to be explicit.
template <class T>
struct is_subtype<T, MaybeObject> : is_subtype<T, Object> {};
template <>
struct is_subtype<MaybeObject, MaybeObject> : std::true_type {};

template <>
struct is_subtype<ExternalReference, RawPtrT> {
  static const bool value = true;
};

inline constexpr MachineType CommonMachineType(MachineType type1,
                                               MachineType type2) {
  return (type1 == type2) ? type1
                          : ((type1.IsTagged() && type2.IsTagged())
                                 ? MachineType::AnyTagged()
                                 : MachineType::None());
}

template <class Type, class Enable = void>
struct MachineTypeOf {
  static constexpr MachineType value = Type::kMachineType;
};

template <class Type, class Enable>
constexpr MachineType MachineTypeOf<Type, Enable>::value;

template <class ObjectSubtype>
struct MachineTypeOf<ObjectSubtype,
                     typename std::enable_if<is_subtype<
                         ObjectSubtype, RawTagged<Address>>::value>::type> {
  static constexpr MachineType value =
      is_subtype<ObjectSubtype, Smi>::value
          ? MachineType::TaggedSigned()
          : is_subtype<ObjectSubtype, HeapObject>::value
                ? MachineType::TaggedPointer()
                : is_subtype<ObjectSubtype, TaggedIndex>::value
                      ? MachineType::TaggedPointer()
                      : MachineType::AnyTagged();
};

template <class ObjectSubtype>
constexpr MachineType MachineTypeOf<
    ObjectSubtype, typename std::enable_if<is_subtype<
                       ObjectSubtype, RawTagged<Address>>::value>::type>::value;

template <>
struct MachineTypeOf<ExternalReference> {
  static constexpr MachineType value = MachineType::Pointer();
};

template <class Type, class Enable = void>
struct MachineRepresentationOf {
  static const MachineRepresentation value = Type::kMachineRepresentation;
};
// If T defines kMachineType, then we take the machine representation from
// there.
template <class T>
struct MachineRepresentationOf<T, base::void_t<decltype(T::kMachineType)>> {
  static const MachineRepresentation value = T::kMachineType.representation();
};
template <class T>
struct MachineRepresentationOf<
    T,
    typename std::enable_if<is_subtype<T, RawTagged<Address>>::value>::type> {
  static constexpr MachineRepresentation value =
      MachineTypeOf<T>::value.representation();
};
template <>
struct MachineRepresentationOf<ExternalReference> {
  static const MachineRepresentation value = RawPtrT::kMachineRepresentation;
};

template <typename T>
constexpr bool IsMachineRepresentationOf(MachineRepresentation r) {
  return MachineRepresentationOf<T>::value == r;
}

template <class T>
constexpr MachineRepresentation PhiMachineRepresentationOf =
    std::is_base_of<Word32T, T>::value ? MachineRepresentation::kWord32
                                       : MachineRepresentationOf<T>::value;

template <class T>
struct is_valid_type_tag {
  static const bool value = is_subtype<T, RawTagged<Address>>::value ||
                            is_subtype<T, UntaggedT>::value ||
                            std::is_same<T, ExternalReference>::value;
  static const bool is_tagged = is_subtype<T, RawTagged<Address>>::value;
};

template <class T1, class T2>
struct is_valid_type_tag<PairT<T1, T2>> {
  static const bool value =
      is_valid_type_tag<T1>::value && is_valid_type_tag<T2>::value;
  static const bool is_tagged = false;
};

template <class T1, class T2>
using UnionT = TaggedUnion<T1, T2>;

using AnyTaggedT = UnionT<Object, MaybeObject>;
using ContextOrEmptyContext = UnionT<Context, Smi>;

// A pointer to a builtin function, used by Torque's function pointers.
using BuiltinPtr = Smi;

template <class T, class U>
struct types_have_common_values
    : public base::disjunction<is_subtype<T, U>, is_subtype<U, T>> {};

template <class U>
struct types_have_common_values<BoolT, U>
    : public types_have_common_values<Word32T, U> {};
template <class U>
struct types_have_common_values<Uint32T, U>
    : public types_have_common_values<Word32T, U> {};
template <class U>
struct types_have_common_values<Int32T, U>
    : public types_have_common_values<Word32T, U> {};
template <class U>
struct types_have_common_values<Uint64T, U>
    : public types_have_common_values<Word64T, U> {};
template <class U>
struct types_have_common_values<Int64T, U>
    : public types_have_common_values<Word64T, U> {};
template <class U>
struct types_have_common_values<IntPtrT, U>
    : public types_have_common_values<WordT, U> {};
template <class U>
struct types_have_common_values<UintPtrT, U>
    : public types_have_common_values<WordT, U> {};
template <class Base, class U, class... Ts>

struct types_have_common_values<TaggedUnionBase<Base, Ts...>, U>
    : public base::disjunction<types_have_common_values<Ts, U>...> {};
template <class Base, class T, class... Us>
struct types_have_common_values<T, TaggedUnionBase<Base, Us...>>
    : public base::disjunction<types_have_common_values<T, Us>...> {};
template <class TBase, class UBase, class... Ts, class... Us>
struct types_have_common_values<TaggedUnionBase<TBase, Ts...>,
                                TaggedUnionBase<UBase, Us...>>
    : public base::disjunction<
          types_have_common_values<Ts, TaggedUnionBase<UBase, Us...>>...> {};

// TNode<T> is an SSA value with the static type tag T, which is one of the
// following:
//   - MaybeObject represents the type of all tagged values, including weak
//     pointers.
//   - a subclass of internal::Object represents a non-weak tagged type.
//   - a subclass of internal::UntaggedT represents an untagged type
//   - ExternalReference
//   - PairT<T1, T2> for an operation returning two values, with types T1
//     and T2
//   - UnionT<T1, T2> represents either a value of type T1 or of type T2.
template <class T>
class TNode {
 public:
  template <class U,
            typename std::enable_if<is_subtype<U, T>::value, int>::type = 0>
  // NOLINTNEXTLINE
  TNode(const TNode<U>& other) V8_NOEXCEPT : node_(other) {
    LazyTemplateChecks();
  }
  TNode(const TNode& other) V8_NOEXCEPT : node_(other) { LazyTemplateChecks(); }
  TNode() : TNode(nullptr) {}

  TNode operator=(TNode other) {
    DCHECK_NOT_NULL(other.node_);
    node_ = other.node_;
    return *this;
  }

  // NOLINTNEXTLINE
  operator compiler::Node*() const { return node_; }

  static TNode UncheckedCast(compiler::Node* node) { return TNode(node); }

 private:
  explicit TNode(compiler::Node* node) : node_(node) { LazyTemplateChecks(); }
  // These checks shouldn't be checked before TNode is actually used.
  void LazyTemplateChecks() {
    static_assert(is_valid_type_tag<T>::value, "invalid type tag");
  }

  compiler::Node* node_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_CODEGEN_TNODE_H_
