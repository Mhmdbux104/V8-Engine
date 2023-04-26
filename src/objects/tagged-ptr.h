// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_TAGGED_PTR_H_
#define V8_OBJECTS_TAGGED_PTR_H_

#include <type_traits>

#include "src/common/globals.h"
#include "src/objects/objects.h"
#include "src/objects/smi.h"

namespace v8 {
namespace internal {

// TODO(leszeks): Remove this once there are no more conversions between
// TaggedPtr and Object.
static constexpr bool kTaggedPtrCanConvertToRawObjects = true;

class TaggedPtrBase {
 public:
  constexpr TaggedPtrBase() = default;

  constexpr Address ptr() const { return ptr_; }

  constexpr bool operator==(TaggedPtrBase other) const {
    return static_cast<Tagged_t>(ptr()) == static_cast<Tagged_t>(other.ptr());
  }
  constexpr bool operator!=(TaggedPtrBase other) const {
    return static_cast<Tagged_t>(ptr()) != static_cast<Tagged_t>(other.ptr());
  }

 protected:
  constexpr explicit TaggedPtrBase(Address ptr) : ptr_(ptr) {}
  Address ptr_;
};

// Implicit comparisons with raw pointers
// TODO(leszeks): Remove once we're using TaggedPtr everywhere.
inline constexpr bool operator==(TaggedPtrBase tagged_ptr, Object obj) {
  static_assert(kTaggedPtrCanConvertToRawObjects);
  return static_cast<Tagged_t>(tagged_ptr.ptr()) ==
         static_cast<Tagged_t>(obj.ptr());
}
inline constexpr bool operator==(Object obj, TaggedPtrBase tagged_ptr) {
  static_assert(kTaggedPtrCanConvertToRawObjects);
  return static_cast<Tagged_t>(obj.ptr()) ==
         static_cast<Tagged_t>(tagged_ptr.ptr());
}
inline constexpr bool operator!=(TaggedPtrBase tagged_ptr, Object obj) {
  static_assert(kTaggedPtrCanConvertToRawObjects);
  return static_cast<Tagged_t>(tagged_ptr.ptr()) !=
         static_cast<Tagged_t>(obj.ptr());
}
inline constexpr bool operator!=(Object obj, TaggedPtrBase tagged_ptr) {
  static_assert(kTaggedPtrCanConvertToRawObjects);
  return static_cast<Tagged_t>(obj.ptr()) !=
         static_cast<Tagged_t>(tagged_ptr.ptr());
}

namespace detail {
// {TaggedPtrObjectRef} is returned by {TaggedPtr::operator->}. It should never
// be stored anywhere or used in any other code; no one should ever have to
// spell out {TaggedPtrObjectRef} in code. Its only purpose is to be
// dereferenced immediately by "operator-> chaining". Returning the address of
// the field is valid because this objects lifetime only ends at the end of the
// full statement.
template <typename T>
class TaggedPtrObjectRef {
 public:
  constexpr T* operator->() { return &object_; }

 private:
  friend class TaggedPtr<T>;
  constexpr explicit TaggedPtrObjectRef(T object) : object_(object) {}
  T object_;
};
}  // namespace detail

template <typename T>
class TaggedPtr final : public TaggedPtrBase {
 public:
  //   // // We have specializations for Smi and Object.
  //   // static_assert(!std::is_same_v<T, Smi>);
  //   // static_assert(!std::is_same_v<T, Object>);
  //   // static_assert(std::is_convertible_v<HeapObject*, T*>);
  //   static_assert(std::is_convertible_v<T*, Object*>);

  constexpr TaggedPtr() = default;

  // Implicit conversion for subclasses.
  template <typename U,
            typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
  constexpr TaggedPtr& operator=(TaggedPtr<U> other) {
    ptr_ = other.ptr();
    return *this;
  }

  // Implicit conversion for subclasses.
  template <typename U,
            typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
  // NOLINTNEXTLINE
  constexpr TaggedPtr(TaggedPtr<U> other) : TaggedPtrBase(other) {}

  // Explicit cast for sub- and superclasses.
  template <typename U>
  static constexpr TaggedPtr<T> cast(TaggedPtr<U> other) {
    static_assert(std::is_convertible_v<U*, T*> ||
                  std::is_convertible_v<T*, U*>);
    return TaggedPtr<T>(T::cast(*other).ptr());
  }
  static constexpr TaggedPtr<T> unchecked_cast(TaggedPtrBase other) {
    // Don't check incoming type for unchecked casts, in case the object
    // definitions are not available.
    return TaggedPtr<T>(other.ptr());
  }
  constexpr T operator*() const { return ToRawPtr(); }
  constexpr detail::TaggedPtrObjectRef<T> operator->() const {
    return detail::TaggedPtrObjectRef<T>{ToRawPtr()};
  }

  constexpr bool is_null() const {
    return static_cast<Tagged_t>(ptr()) == static_cast<Tagged_t>(kNullAddress);
  }

  bool IsHeapObject() const { return true; }
  bool IsSmi() const { return false; }

#define IS_TYPE_FUNCTION_DEF(type_)                         \
  bool Is##type_() const { return ToRawPtr().Is##type_(); } \
  bool Is##type_(PtrComprCageBase cage_base) const {        \
    return ToRawPtr().Is##type_(cage_base);                 \
  }
  HEAP_OBJECT_TYPE_LIST(IS_TYPE_FUNCTION_DEF)
  IS_TYPE_FUNCTION_DEF(HashTableBase)
  IS_TYPE_FUNCTION_DEF(SmallOrderedHashTable)
#undef IS_TYPE_FUNCTION_DEF

  // Implicit conversions to/from raw pointers
  // TODO(leszeks): Remove once we're using TaggedPtr everywhere.
  template <typename U,
            typename = std::enable_if_t<std::is_convertible_v<U*, T*>>>
  // NOLINTNEXTLINE
  constexpr TaggedPtr(U raw) : TaggedPtrBase(raw.ptr()) {
    static_assert(kTaggedPtrCanConvertToRawObjects);
  }
  template <typename U,
            typename = std::enable_if_t<std::is_convertible_v<T*, U*>>>
  // NOLINTNEXTLINE
  constexpr operator U() {
    static_assert(kTaggedPtrCanConvertToRawObjects);
    return ToRawPtr();
  }
  // Explicit cast for sub- and superclasses.
  template <typename U>
  static constexpr TaggedPtr<T> cast(U other) {
    static_assert(kTaggedPtrCanConvertToRawObjects);
    return TaggedPtr<T>::cast(TaggedPtr<U>(other));
  }

 private:
  // Handles of the same type are allowed to access the Address constructor.
  friend class Handle<T>;

  using TaggedPtrBase::TaggedPtrBase;
  constexpr T ToRawPtr() const { return T::unchecked_cast(Object(ptr())); }
};

template <>
class TaggedPtr<Object> : public TaggedPtrBase {
 public:
  // Allow TaggedPtr<Object> to be created from any address.
  constexpr explicit TaggedPtr(Address o) : TaggedPtrBase(o) {}

  // Implicit conversion for subclasses -- all classes are subclasses of Object,
  // so allow all tagged pointers.
  // NOLINTNEXTLINE
  constexpr TaggedPtr(TaggedPtrBase other) : TaggedPtrBase(other.ptr()) {}
  constexpr TaggedPtr& operator=(TaggedPtrBase other) {
    ptr_ = other.ptr();
    return *this;
  }

  // Similarly, allow all casts.
  static constexpr TaggedPtr<Object> cast(TaggedPtrBase other) {
    return TaggedPtr<Object>(other);
  }
  static constexpr TaggedPtr<Object> unchecked_cast(TaggedPtrBase other) {
    return TaggedPtr<Object>(other);
  }

  constexpr Object operator*() { return ToRawPtr(); }
  constexpr detail::TaggedPtrObjectRef<Object> operator->() {
    return detail::TaggedPtrObjectRef<Object>{ToRawPtr()};
  }

  bool IsHeapObject() const { return ToRawPtr().IsHeapObject(); }
  bool IsSmi() const { return ToRawPtr().IsSmi(); }

#define IS_TYPE_FUNCTION_DEF(type_)                  \
  template <typename U = void>                       \
  bool Is##type_() const {                           \
    return ToRawPtr().Is##type_();                   \
  }                                                  \
  template <typename U = void>                       \
  bool Is##type_(PtrComprCageBase cage_base) const { \
    return ToRawPtr().Is##type_(cage_base);          \
  }
  HEAP_OBJECT_TYPE_LIST(IS_TYPE_FUNCTION_DEF)
  IS_TYPE_FUNCTION_DEF(HashTableBase)
  IS_TYPE_FUNCTION_DEF(SmallOrderedHashTable)
#undef IS_TYPE_FUNCTION_DEF

  // Implicit conversions to/from raw pointers
  // TODO(leszeks): Remove once we're using TaggedPtr everywhere.
  // NOLINTNEXTLINE
  constexpr TaggedPtr(Object raw) : TaggedPtrBase(raw.ptr()) {
    static_assert(kTaggedPtrCanConvertToRawObjects);
  }
  template <typename U,
            typename = std::enable_if_t<std::is_convertible_v<Object*, U*>>>
  // NOLINTNEXTLINE
  constexpr operator U() {
    static_assert(kTaggedPtrCanConvertToRawObjects);
    return ToRawPtr();
  }

 private:
  constexpr Object ToRawPtr() const { return Object(ptr()); }
};

// Specialization for Smi disallowing any implict creation or access via ->, but
// offering instead a cast from Object and an int32_t value() method.
template <>
class TaggedPtr<Smi> : public TaggedPtrBase {
 public:
  // No implicit conversions from other tagged pointers.

  // Explicit cast for sub- and superclasses (in practice, only Object will pass
  // this static assert).
  template <typename U>
  static constexpr TaggedPtr<Smi> cast(TaggedPtr<U> other) {
    static_assert(std::is_convertible_v<U*, Smi*>);
    return TaggedPtr<Smi>(Smi::cast(*other).ptr());
  }
  static constexpr TaggedPtr<Smi> unchecked_cast(TaggedPtrBase other) {
    return TaggedPtr<Smi>(other.ptr());
  }

  bool IsHeapObject() const { return false; }
  bool IsSmi() const { return true; }

  constexpr int32_t value() const { return Smi(ptr_).value(); }

  // Implicit conversions to/from raw pointers
  // TODO(leszeks): Remove once we're using TaggedPtr everywhere.
  // NOLINTNEXTLINE
  constexpr TaggedPtr(Smi raw) : TaggedPtrBase(raw.ptr()) {
    static_assert(kTaggedPtrCanConvertToRawObjects);
  }
  template <typename U,
            typename = std::enable_if_t<std::is_convertible_v<Smi*, U*>>>
  // NOLINTNEXTLINE
  constexpr operator U() {
    static_assert(kTaggedPtrCanConvertToRawObjects);
    return Smi(ptr_);
  }

  // Access via ->, remove once Smi doesn't have its own address.
  constexpr Smi operator*() { return Smi(ptr_); }
  constexpr detail::TaggedPtrObjectRef<Smi> operator->() {
    return detail::TaggedPtrObjectRef<Smi>(Smi(ptr_));
  }

 private:
  // Handles of the same type are allowed to access the Address constructor.
  friend class Handle<Smi>;

  using TaggedPtrBase::TaggedPtrBase;
};

static_assert(TaggedPtr<HeapObject>().is_null());

// Deduction guide to simplify Foo->TaggedPtr<Foo> transition.
// TODO(leszeks): Remove once we're using TaggedPtr everywhere.
static_assert(kTaggedPtrCanConvertToRawObjects);
template <class T>
TaggedPtr(T object) -> TaggedPtr<T>;

template <typename T>
inline std::ostream& operator<<(std::ostream& os, TaggedPtr<T> o) {
  return os << *o;
}

template <typename T>
struct RemoveTaggedPtr {
  using type = T;
};

template <typename T>
struct RemoveTaggedPtr<TaggedPtr<T>> {
  using type = T;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_TAGGED_PTR_H_
