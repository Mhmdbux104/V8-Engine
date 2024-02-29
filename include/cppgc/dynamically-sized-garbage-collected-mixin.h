// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_DYNAMICALLY_SIZED_GARBAGE_COLLECTED_MIXIN_H_
#define INCLUDE_CPPGC_DYNAMICALLY_SIZED_GARBAGE_COLLECTED_MIXIN_H_

#include <algorithm>
#include <cstdint>
#include <span>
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

template <typename ConcreteType, typename FieldType>
class CPPGC_EMPTY_BASES DynamicallySizedGarbageCollectedMixin {
  static constexpr size_t kObjectEnd =
      std::is_empty_v<ConcreteType> ? 0 : sizeof(ConcreteType);
  static constexpr size_t kPadding =
      (kObjectEnd % std::alignment_of_v<FieldType> == 0)
          ? 0
          : (std::alignment_of_v<FieldType> -
             (kObjectEnd % std::alignment_of_v<FieldType>));
  static constexpr size_t kFieldsOffset = kObjectEnd + kPadding;

 public:
  using IsUsingAdditionalBytesMarker = void;

  static AdditionalBytes AdditionalBytesForDynamicFields(size_t element_count) {
    static_assert(std::is_final_v<ConcreteType>);
    static_assert(IsGarbageCollectedTypeV<ConcreteType>);
    if (kFieldsOffset == 0 && element_count == 0) {
      return AdditionalBytes(0);
    }
    size_t bytes_for_fields = sizeof(FieldType) * element_count;
    CPPGC_DCHECK(bytes_for_fields + kFieldsOffset >= sizeof(ConcreteType));
    return AdditionalBytes(bytes_for_fields + kFieldsOffset -
                           sizeof(ConcreteType));
  }

  size_t DynamicFieldsCount() const;

  FieldType& DynamicFieldAt(size_t index);
  const FieldType& DynamicFieldAt(size_t index) const;

  std::span<FieldType> DynamicFields();
  const std::span<FieldType> DynamicFields() const;

  void Trace(cppgc::Visitor*) const
    requires internal::IsTraceableV<FieldType>;
};

template <typename ConcreteType, typename FieldType>
size_t DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType>::DynamicFieldsCount() const {
  const size_t object_size = subtle::ObjectSizeTrait<ConcreteType>::GetSize(
      *static_cast<const ConcreteType*>(this));
  const size_t bytes_for_fields = object_size - kFieldsOffset;
  if constexpr (kFieldsOffset == 0) {
    if (bytes_for_fields < sizeof(FieldType)) {
      // object_size == sizeof(ConcreteType) rounded up to
      // kAllocationGranularity.
      CPPGC_DCHECK(object_size - sizeof(ConcreteType) <
                   internal::api_constants::kAllocationGranularity);
      return 0;
    }
  }
  CPPGC_DCHECK(bytes_for_fields % sizeof(FieldType) == 0);
  return bytes_for_fields / sizeof(FieldType);
}

template <typename ConcreteType, typename FieldType>
FieldType&
DynamicallySizedGarbageCollectedMixin<ConcreteType, FieldType>::DynamicFieldAt(
    size_t index) {
  CPPGC_DCHECK(index < DynamicFieldsCount());
  FieldType* first_field = reinterpret_cast<FieldType*>(
      reinterpret_cast<uintptr_t>(static_cast<ConcreteType*>(this)) +
      kFieldsOffset);
  CPPGC_DCHECK(reinterpret_cast<uintptr_t>(first_field) %
                   std::alignment_of_v<FieldType> ==
               0);
  return first_field[index];
}

template <typename ConcreteType, typename FieldType>
const FieldType&
DynamicallySizedGarbageCollectedMixin<ConcreteType, FieldType>::DynamicFieldAt(
    size_t index) const {
  return const_cast<
             DynamicallySizedGarbageCollectedMixin<ConcreteType, FieldType>*>(
             this)
      ->DynamicFieldAt(index);
}

template <typename ConcreteType, typename FieldType>
std::span<FieldType> DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType>::DynamicFields() {
  return std::span{&DynamicFieldAt(0), DynamicFieldsCount()};
}

template <typename ConcreteType, typename FieldType>
const std::span<FieldType> DynamicallySizedGarbageCollectedMixin<
    ConcreteType, FieldType>::DynamicFields() const {
  return const_cast<
             DynamicallySizedGarbageCollectedMixin<ConcreteType, FieldType>*>(
             this)
      ->DynamicFields();
}

template <typename ConcreteType, typename FieldType>
void DynamicallySizedGarbageCollectedMixin<ConcreteType, FieldType>::Trace(
    Visitor* visitor) const
  requires internal::IsTraceableV<FieldType>
{
  static auto IsVTableInitialized = [](const void* field) {
    return !!(*reinterpret_cast<const size_t*>(field));
  };
  std::span<FieldType> fields = DynamicFields();
  for (FieldType& field : fields) {
    if (!std::is_polymorphic_v<FieldType> || IsVTableInitialized(&field)) {
      visitor->Trace(field);
    }
  }
}

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_DYNAMICALLY_SIZED_GARBAGE_COLLECTED_MIXIN_H_
