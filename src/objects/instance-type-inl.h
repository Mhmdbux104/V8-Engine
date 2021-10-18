// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_INSTANCE_TYPE_INL_H_
#define V8_OBJECTS_INSTANCE_TYPE_INL_H_

#include "src/base/bounds.h"
#include "src/execution/isolate-utils-inl.h"
#include "src/objects/instance-type.h"
#include "src/objects/map-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

namespace InstanceTypeChecker {

// Define type checkers for classes with single instance type.
#define INSTANCE_TYPE_CHECKER(type, forinstancetype)              \
  V8_INLINE constexpr bool Is##type(InstanceType instance_type) { \
    return instance_type == forinstancetype;                      \
  }

INSTANCE_TYPE_CHECKERS_SINGLE(INSTANCE_TYPE_CHECKER)
#undef INSTANCE_TYPE_CHECKER

// Checks if value is in range [lower_limit, higher_limit] using a single
// branch. Assumes that the input instance type is valid.
template <InstanceType lower_limit, InstanceType upper_limit>
struct InstanceRangeChecker {
  static constexpr bool Check(InstanceType value) {
    return base::IsInRange(value, lower_limit, upper_limit);
  }
};
template <InstanceType upper_limit>
struct InstanceRangeChecker<FIRST_TYPE, upper_limit> {
  static constexpr bool Check(InstanceType value) {
    DCHECK_LE(FIRST_TYPE, value);
    return value <= upper_limit;
  }
};
template <InstanceType lower_limit>
struct InstanceRangeChecker<lower_limit, LAST_TYPE> {
  static constexpr bool Check(InstanceType value) {
    DCHECK_GE(LAST_TYPE, value);
    return value >= lower_limit;
  }
};

// Define type checkers for classes with ranges of instance types.
#define INSTANCE_TYPE_CHECKER_RANGE(type, first_instance_type,             \
                                    last_instance_type)                    \
  V8_INLINE constexpr bool Is##type(InstanceType instance_type) {          \
    return InstanceRangeChecker<first_instance_type,                       \
                                last_instance_type>::Check(instance_type); \
  }
INSTANCE_TYPE_CHECKERS_RANGE(INSTANCE_TYPE_CHECKER_RANGE)
#undef INSTANCE_TYPE_CHECKER_RANGE

V8_INLINE constexpr bool IsHeapObject(InstanceType instance_type) {
  return true;
}

V8_INLINE constexpr bool IsInternalizedString(InstanceType instance_type) {
  STATIC_ASSERT(kNotInternalizedTag != 0);
  return (instance_type & (kIsNotStringMask | kIsNotInternalizedMask)) ==
         (kStringTag | kInternalizedTag);
}

V8_INLINE constexpr bool IsExternalString(InstanceType instance_type) {
  return (instance_type & (kIsNotStringMask | kStringRepresentationMask)) ==
         kExternalStringTag;
}

V8_INLINE constexpr bool IsThinString(InstanceType instance_type) {
  return (instance_type & kStringRepresentationMask) == kThinStringTag;
}

V8_INLINE constexpr bool IsFreeSpaceOrFiller(InstanceType instance_type) {
  return instance_type == FREE_SPACE_TYPE || instance_type == FILLER_TYPE;
}

}  // namespace InstanceTypeChecker

// INSTANCE_TYPE_CHECKERS macro defines some "types" that do not have
// respective C++ classes (see TypedArrayConstructor, FixedArrayExact) or
// the respective C++ couterpart is actually a template (see HashTable).
// So in order to keep the implementation of UniqueMapChecker<> simple, we
// declare a parallel set of "types" that will be used as template arguments
// for UniqueMapChecker<> type traits.
namespace InstanceTypeTraits {

#define DECL_TYPE(type, ...) class type;
INSTANCE_TYPE_CHECKERS(DECL_TYPE)
TORQUE_INSTANCE_CHECKERS_MULTIPLE_FULLY_DEFINED(DECL_TYPE)
TORQUE_INSTANCE_CHECKERS_MULTIPLE_ONLY_DECLARED(DECL_TYPE)
HEAP_OBJECT_TYPE_LIST(DECL_TYPE)
#undef DECL_TYPE

template <typename T>
struct UniqueMapChecker {
  static const bool kHasUniqueMap = false;

  static inline bool HasMap(Object map, ReadOnlyRoots roots) {
    UNREACHABLE();
    return false;
  }
};

#define DEF_HAS_UNIQUE_MAP(V, rootIndexName, rootAccessorName, class_name) \
  template <>                                                              \
  struct UniqueMapChecker<InstanceTypeTraits::class_name> {                \
    static const bool kHasUniqueMap = true;                                \
                                                                           \
    static inline bool HasMap(Object map, ReadOnlyRoots roots) {           \
      return map == Object(roots.at(RootIndex::k##rootIndexName));         \
    }                                                                      \
  };

UNIQUE_LEAF_INSTANCE_TYPE_MAP_LIST_GENERATOR(DEF_HAS_UNIQUE_MAP, _)
#undef DEF_HAS_UNIQUE_MAP

}  // namespace InstanceTypeTraits

#define TYPE_CHECKER(type, ...)                                           \
  bool HeapObject::Is##type() const {                                     \
    PtrComprCageBase cage_base = GetPtrComprCageBase(*this);              \
    if (V8_EXTERNAL_CODE_SPACE_BOOL) {                                    \
      Map map_object = map(cage_base);                                    \
      ReadOnlyRoots roots = GetReadOnlyRoots();                           \
      bool is_code = map_object == Object(roots.at(RootIndex::kCodeMap)); \
      if (std::is_same<InstanceTypeTraits::type,                          \
                       InstanceTypeTraits::Code>::value) {                \
        return is_code;                                                   \
      }                                                                   \
      /* The method is not IsCode(), but the map is the CodeMap, so */    \
      /* return false. */                                                 \
      if (is_code) {                                                      \
        return false;                                                     \
      }                                                                   \
      /* Fallthrough to checking map instance type. */                    \
    }                                                                     \
    return HeapObject::Is##type(cage_base);                               \
  }                                                                       \
  bool HeapObject::Is##type(PtrComprCageBase cage_base) const {           \
    Map map_object = map(cage_base);                                      \
    if (V8_EXTERNAL_CODE_SPACE_BOOL) {                                    \
      using UniqueMapChecker =                                            \
          InstanceTypeTraits::UniqueMapChecker<InstanceTypeTraits::type>; \
      if (UniqueMapChecker::kHasUniqueMap) {                              \
        return UniqueMapChecker::HasMap(map_object, GetReadOnlyRoots());  \
      }                                                                   \
    }                                                                     \
    return InstanceTypeChecker::Is##type(map_object.instance_type());     \
  }

// TODO(v8:7786): For instance types that have a single map instance on the
// roots, and when that map is a embedded in the binary, compare against the map
// pointer rather than looking up the instance type.
INSTANCE_TYPE_CHECKERS(TYPE_CHECKER)

#undef TYPE_CHECKER

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_INSTANCE_TYPE_INL_H_
