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

inline bool IsVTableInitialized(const void* object_payload) {
  return !!(*reinterpret_cast<const size_t*>(object_payload));
}

}  // namespace internal

template <typename ConcreteType, typename FieldType,
          bool kNeedsDestruction =
              !std::is_trivially_destructible<FieldType>::value>
class CPPGC_EMPTY_BASES DynamicallySizedGarbageCollectedMixin {
 public:
  using IsUsingAdditionalBytesMarker = void;

  ~DynamicallySizedGarbageCollectedMixin()
    requires(!kNeedsDestruction)
  = default;

  ~DynamicallySizedGarbageCollectedMixin()
    requires(kNeedsDestruction);

  static constexpr size_t kNoElements = 0;

  static AdditionalBytes AdditionalBytesForCapacity(size_t element_count) {
    static_assert(std::is_final_v<ConcreteType>);
    static_assert(IsGarbageCollectedTypeV<ConcreteType>);
    if (element_count == 0) {
      return AdditionalBytes(0);
    }
    size_t bytes_for_fields = sizeof(FieldType) * element_count;
    CPPGC_DCHECK(bytes_for_fields + Offset() >= sizeof(ConcreteType));
    return AdditionalBytes(bytes_for_fields + Offset() - sizeof(ConcreteType));
  }

 protected:
  size_t Capacity() const;

  FieldType& At(size_t index);
  const FieldType& At(size_t index) const;

  FieldType* ToArray();
  const FieldType* ToArray() const;

  static ConcreteType* FromArray(FieldType* array) {
    CPPGC_DCHECK(reinterpret_cast<uintptr_t>(array) %
                     std::alignment_of_v<FieldType> ==
                 0);
    ConcreteType* object_start = reinterpret_cast<ConcreteType*>(
        reinterpret_cast<uintptr_t>(array) - Offset());
    return object_start;
  }

  static const ConcreteType* FromArray(const FieldType* array) {
    return FromArray(const_cast<FieldType*>(array));
  }

  void TraceDelegate(cppgc::Visitor*) const
    requires(!internal::IsTraceableV<FieldType>)
  {}
  void TraceDelegate(cppgc::Visitor*) const
    requires(internal::IsTraceableV<FieldType>);

 private:
  static size_t Offset() {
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
};

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
size_t DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::Capacity() const {
  const size_t object_size = subtle::ObjectSizeTrait<ConcreteType>::GetSize(
      *static_cast<const ConcreteType*>(this));
  const size_t bytes_for_fields = object_size - Offset();
  if constexpr (sizeof(ConcreteType) <
                internal::api_constants::kAllocationGranularity) {
    if (bytes_for_fields < sizeof(FieldType)) {
      CPPGC_DCHECK(Offset() == 0);
      CPPGC_DCHECK(bytes_for_fields ==
                   internal::api_constants::kAllocationGranularity);
      return 0;
    }
  }
  CPPGC_DCHECK(
      (sizeof(FieldType) % internal::api_constants::kAllocationGranularity !=
       0) ||
      (bytes_for_fields % sizeof(FieldType) == 0));
  CPPGC_DCHECK(
      (sizeof(FieldType) % internal::api_constants::kAllocationGranularity ==
       0) ||
      (bytes_for_fields % sizeof(FieldType) <
       internal::api_constants::kAllocationGranularity));
  return bytes_for_fields / sizeof(FieldType);
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
FieldType& DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::At(size_t index) {
  // ToArray() might still be called even if Capacity() is 0.
  CPPGC_DCHECK((index < Capacity()) ||
               (index == Capacity() && (Capacity() == kNoElements)));
  FieldType* first_field = reinterpret_cast<FieldType*>(
      reinterpret_cast<uintptr_t>(static_cast<ConcreteType*>(this)) + Offset());
  CPPGC_DCHECK(reinterpret_cast<uintptr_t>(first_field) %
                   std::alignment_of_v<FieldType> ==
               0);
  return first_field[index];
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
const FieldType& DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::At(size_t index) const {
  return const_cast<DynamicallySizedGarbageCollectedMixin<
      ConcreteType, FieldType, kNeedsDestruction>*>(this)
      ->At(index);
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
FieldType* DynamicallySizedGarbageCollectedMixin<ConcreteType, FieldType,
                                                 kNeedsDestruction>::ToArray() {
  return &At(0);
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
const FieldType* DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType, kNeedsDestruction>::ToArray() const {
  return const_cast<DynamicallySizedGarbageCollectedMixin<
      ConcreteType, FieldType, kNeedsDestruction>*>(this)
      ->ToArray();
}

template <typename ConcreteType, typename FieldType, bool kNeedsDestruction>
DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType,
    kNeedsDestruction>::~DynamicallySizedGarbageCollectedMixin()
  requires(kNeedsDestruction)
{
  const size_t fields_count = Capacity();
  if (fields_count == 0) return;

  const FieldType* fields = ToArray();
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
    ConcreteType, FieldType, kNeedsDestruction>::TraceDelegate(Visitor* visitor)
    const
  requires(internal::IsTraceableV<FieldType>)
{
  const size_t fields_count = Capacity();
  if (fields_count == 0) return;

  const FieldType* fields = ToArray();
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
