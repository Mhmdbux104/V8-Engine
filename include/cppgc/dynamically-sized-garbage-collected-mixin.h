// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_DYNAMICALLY_SIZED_GARBAGE_COLLECTED_MIXIN_H_
#define INCLUDE_CPPGC_DYNAMICALLY_SIZED_GARBAGE_COLLECTED_MIXIN_H_

#include <algorithm>
#include <cstdint>
#include <type_traits>

#include "cppgc/allocation.h"
#include "cppgc/internal/api-constants.h"
#include "cppgc/internal/logging.h"
#include "cppgc/object-size-trait.h"
#include "cppgc/type-traits.h"
#include "cppgc/visitor.h"

namespace cppgc {

#if defined(V8_OS_WIN)
#define CPPGC_EMPTY_BASES __declspec(empty_bases)
#else
#define CPPGC_EMPTY_BASES /* NOT SUPPORTED */
#endif

namespace internal {

// `ConditionalDestructor` defines the destructor of the derived object.
// This base is used in order to completely avoid creating a destructor
// for an object that does not need to be destructed. By doing so,
// the clang compiler will have correct information about whether or not
// the object has a trivial destructor.
template <typename Derived, bool kNeedsDestruction>
class CPPGC_EMPTY_BASES ConditionalDestructor;

template <typename Derived>
class ConditionalDestructor<Derived, true> {
 public:
  ~ConditionalDestructor() { static_cast<Derived*>(this)->Finalize(); }
};

template <typename Derived>
class ConditionalDestructor<Derived, false> {};

inline bool IsVTableInitialized(const void* object_payload) {
  return !!(*reinterpret_cast<const size_t*>(object_payload));
}

}  // namespace internal

template <typename ConcreteType, typename FieldType,
          bool kNeedsDestruction =
              !std::is_trivially_destructible<FieldType>::value>
class CPPGC_EMPTY_BASES DynamicallySizedGarbageCollectedMixin
    : internal::ConditionalDestructor<
          DynamicallySizedGarbageCollectedMixin<ConcreteType, FieldType,
                                                kNeedsDestruction>,
          kNeedsDestruction> {
 public:
  using IsUsingAdditionalBytesMarker = void;

 protected:
  static AdditionalBytes AdditionalBytesForDynamicFields(size_t element_count) {
    static_assert(std::is_final_v<ConcreteType>);
    static_assert(IsGarbageCollectedTypeV<ConcreteType>);
    if (element_count == 0) {
      return AdditionalBytes(0);
    }
    size_t bytes_for_fields = sizeof(FieldType) * element_count;
    CPPGC_DCHECK(bytes_for_fields + GetDynamicFieldsOffset() >=
                 sizeof(ConcreteType));
    return AdditionalBytes(bytes_for_fields + GetDynamicFieldsOffset() -
                           sizeof(ConcreteType));
  }

  size_t DynamicFieldsCount() const;

  FieldType& DynamicFieldAt(size_t index);
  const FieldType& DynamicFieldAt(size_t index) const;

  FieldType* DynamicFieldsToArray();
  const FieldType* DynamicFieldsToArray() const;

  static ConcreteType* FromDynamicFieldsArray(FieldType* array) {
    CPPGC_DCHECK(reinterpret_cast<uintptr_t>(array) %
                     std::alignment_of_v<FieldType> ==
                 0);
    ConcreteType* object_start = reinterpret_cast<ConcreteType*>(
        reinterpret_cast<uintptr_t>(array) - GetDynamicFieldsOffset());
    return object_start;
  }

  static const ConcreteType* FromDynamicFieldsArray(const FieldType* array) {
    return FromDynamicFieldsArray(const_cast<FieldType*>(array));
  }

  void Finalize();

  void Trace(cppgc::Visitor*) const
    requires internal::IsTraceableV<FieldType>;

 private:
  static size_t GetDynamicFieldsOffset() {
    static constexpr size_t kObjectEnd =
        std::is_empty_v<ConcreteType> ? 0 : sizeof(ConcreteType);
    static constexpr size_t kPadding =
        (kObjectEnd % std::alignment_of_v<FieldType> == 0)
            ? 0
            : (std::alignment_of_v<FieldType> -
               (kObjectEnd % std::alignment_of_v<FieldType>));
    static constexpr size_t kFieldsOffset = kObjectEnd + kPadding;
    return kFieldsOffset;
  }

  friend class internal::ConditionalDestructor<
      DynamicallySizedGarbageCollectedMixin, kNeedsDestruction>;
};

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
size_t DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::DynamicFieldsCount() const {
  const size_t object_size = subtle::ObjectSizeTrait<ConcreteType>::GetSize(
      *static_cast<const ConcreteType*>(this));
  const size_t bytes_for_fields = object_size - GetDynamicFieldsOffset();
  if constexpr (sizeof(ConcreteType) <
                internal::api_constants::kAllocationGranularity) {
    if (bytes_for_fields < sizeof(FieldType)) {
      CPPGC_DCHECK(GetDynamicFieldsOffset() == 0);
      CPPGC_DCHECK(bytes_for_fields ==
                   internal::api_constants::kAllocationGranularity);
      return 0;
    }
  }
  fprintf(stderr, "bytes_for_fields = %zu\tsizeof(FieldType) = %zu\n",
          bytes_for_fields, sizeof(FieldType));
  CPPGC_DCHECK(bytes_for_fields % sizeof(FieldType) == 0);
  return bytes_for_fields / sizeof(FieldType);
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
FieldType& DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::DynamicFieldAt(size_t index) {
  CPPGC_DCHECK(index < DynamicFieldsCount());
  FieldType* first_field = reinterpret_cast<FieldType*>(
      reinterpret_cast<uintptr_t>(static_cast<ConcreteType*>(this)) +
      GetDynamicFieldsOffset());
  CPPGC_DCHECK(reinterpret_cast<uintptr_t>(first_field) %
                   std::alignment_of_v<FieldType> ==
               0);
  return first_field[index];
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
const FieldType& DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::DynamicFieldAt(size_t index)
    const {
  return const_cast<DynamicallySizedGarbageCollectedMixin<
      ConcreteType, FieldType, kNeedsDestruction>*>(this)
      ->DynamicFieldAt(index);
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
FieldType* DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::DynamicFieldsToArray() {
  return &DynamicFieldAt(0);
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
const FieldType* DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::DynamicFieldsToArray() const {
  return const_cast<DynamicallySizedGarbageCollectedMixin<
      ConcreteType, FieldType, kNeedsDestruction>*>(this)
      ->DynamicFieldsToArray();
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
void DynamicallySizedGarbageCollectedMixin<ConcreteType, FieldType,
                                           kNeedsDestruction>::Finalize() {
  static_assert(kNeedsDestruction);

  const size_t fields_count = DynamicFieldsCount();
  if (fields_count == 0) return;

  const FieldType* fields = DynamicFieldsToArray();
  for (size_t i = 0; i < fields_count; ++i) {
    const FieldType& field = fields[i];
    if (!std::is_polymorphic_v<FieldType> ||
        internal::IsVTableInitialized(&field)) {
      field.~FieldType();
    }
  }
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
void DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::Trace(Visitor* visitor) const
  requires internal::IsTraceableV<FieldType>
{
  const size_t fields_count = DynamicFieldsCount();
  if (fields_count == 0) return;

  const FieldType* fields = DynamicFieldsToArray();
  for (size_t i = 0; i < fields_count; ++i) {
    const FieldType& field = fields[i];
    if (!std::is_polymorphic_v<FieldType> ||
        internal::IsVTableInitialized(&field)) {
      visitor->Trace(field);
    }
  }
}

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_DYNAMICALLY_SIZED_GARBAGE_COLLECTED_MIXIN_H_
