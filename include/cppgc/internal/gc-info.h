// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_INTERNAL_GC_INFO_H_
#define INCLUDE_CPPGC_INTERNAL_GC_INFO_H_

#include <atomic>
#include <cstdint>
#include <type_traits>

#include "cppgc/internal/finalizer-trait.h"
#include "cppgc/internal/name-trait.h"
#include "cppgc/trace-trait.h"
#include "v8config.h"  // NOLINT(build/include_directory)

namespace blink {
class ScriptStreamer;
class ResourceScriptStreamer;
}  // namespace blink

namespace cppgc {
namespace internal {

enum class FinalizationType : uint8_t {
  kMainThread,
  kConcurrent,
};

template <typename T>
struct FinalizationTypeForType {
  static constexpr FinalizationType value = FinalizationType::kMainThread;
};

template <>
struct FinalizationTypeForType<blink::ResourceScriptStreamer> {
  static constexpr auto value = FinalizationType::kConcurrent;
};

template <>
struct FinalizationTypeForType<blink::ScriptStreamer> {
  static constexpr auto value = FinalizationType::kConcurrent;
};

using GCInfoIndex = uint16_t;

struct V8_EXPORT EnsureGCInfoIndexTrait final {
  // Acquires a new GC info object and returns the index. In addition, also
  // updates `registered_index` atomically.
  template <typename T>
  V8_INLINE static GCInfoIndex EnsureIndex(
      std::atomic<GCInfoIndex>& registered_index) {
    return EnsureGCInfoIndexTraitDispatch<T>{}(registered_index);
  }

 private:
  template <typename T, bool = std::is_polymorphic<T>::value,
            bool = FinalizerTrait<T>::HasFinalizer(),
            bool = NameTrait<T>::HasNonHiddenName()>
  struct EnsureGCInfoIndexTraitDispatch;

  static GCInfoIndex EnsureGCInfoIndexPolymorphic(std::atomic<GCInfoIndex>&,
                                                  TraceCallback,
                                                  FinalizationCallback,
                                                  NameCallback,
                                                  FinalizationType);
  static GCInfoIndex EnsureGCInfoIndexPolymorphic(std::atomic<GCInfoIndex>&,
                                                  TraceCallback,
                                                  FinalizationCallback,
                                                  FinalizationType);
  static GCInfoIndex EnsureGCInfoIndexPolymorphic(std::atomic<GCInfoIndex>&,
                                                  TraceCallback, NameCallback,
                                                  FinalizationType);
  static GCInfoIndex EnsureGCInfoIndexPolymorphic(std::atomic<GCInfoIndex>&,
                                                  TraceCallback,
                                                  FinalizationType);
  static GCInfoIndex EnsureGCInfoIndexNonPolymorphic(std::atomic<GCInfoIndex>&,
                                                     TraceCallback,
                                                     FinalizationCallback,
                                                     NameCallback,
                                                     FinalizationType);
  static GCInfoIndex EnsureGCInfoIndexNonPolymorphic(std::atomic<GCInfoIndex>&,
                                                     TraceCallback,
                                                     FinalizationCallback,
                                                     FinalizationType);
  static GCInfoIndex EnsureGCInfoIndexNonPolymorphic(std::atomic<GCInfoIndex>&,
                                                     TraceCallback,
                                                     NameCallback,
                                                     FinalizationType);
  static GCInfoIndex EnsureGCInfoIndexNonPolymorphic(std::atomic<GCInfoIndex>&,
                                                     TraceCallback,
                                                     FinalizationType);
};

#define DISPATCH(is_polymorphic, has_finalizer, has_non_hidden_name, function) \
  template <typename T>                                                        \
  struct EnsureGCInfoIndexTrait::EnsureGCInfoIndexTraitDispatch<               \
      T, is_polymorphic, has_finalizer, has_non_hidden_name> {                 \
    V8_INLINE GCInfoIndex                                                      \
    operator()(std::atomic<GCInfoIndex>& registered_index) {                   \
      return function;                                                         \
    }                                                                          \
  };

// --------------------------------------------------------------------- //
// DISPATCH(is_polymorphic, has_finalizer, has_non_hidden_name, function)
// --------------------------------------------------------------------- //
DISPATCH(true, true, true,                                                    //
         EnsureGCInfoIndexPolymorphic(registered_index,                       //
                                      TraceTrait<T>::Trace,                   //
                                      FinalizerTrait<T>::kCallback,           //
                                      NameTrait<T>::GetName,                  //
                                      FinalizationTypeForType<T>::value))     //
DISPATCH(true, true, false,                                                   //
         EnsureGCInfoIndexPolymorphic(registered_index,                       //
                                      TraceTrait<T>::Trace,                   //
                                      FinalizerTrait<T>::kCallback,           //
                                      FinalizationTypeForType<T>::value))     //
DISPATCH(true, false, true,                                                   //
         EnsureGCInfoIndexPolymorphic(registered_index,                       //
                                      TraceTrait<T>::Trace,                   //
                                      NameTrait<T>::GetName,                  //
                                      FinalizationTypeForType<T>::value))     //
DISPATCH(true, false, false,                                                  //
         EnsureGCInfoIndexPolymorphic(registered_index,                       //
                                      TraceTrait<T>::Trace,                   //
                                      FinalizationTypeForType<T>::value))     //
DISPATCH(false, true, true,                                                   //
         EnsureGCInfoIndexNonPolymorphic(registered_index,                    //
                                         TraceTrait<T>::Trace,                //
                                         FinalizerTrait<T>::kCallback,        //
                                         NameTrait<T>::GetName,               //
                                         FinalizationTypeForType<T>::value))  //
DISPATCH(false, true, false,                                                  //
         EnsureGCInfoIndexNonPolymorphic(registered_index,                    //
                                         TraceTrait<T>::Trace,                //
                                         FinalizerTrait<T>::kCallback,        //
                                         FinalizationTypeForType<T>::value))  //
DISPATCH(false, false, true,                                                  //
         EnsureGCInfoIndexNonPolymorphic(registered_index,                    //
                                         TraceTrait<T>::Trace,                //
                                         NameTrait<T>::GetName,               //
                                         FinalizationTypeForType<T>::value))  //
DISPATCH(false, false, false,                                                 //
         EnsureGCInfoIndexNonPolymorphic(registered_index,                    //
                                         TraceTrait<T>::Trace,                //
                                         FinalizationTypeForType<T>::value))  //

#undef DISPATCH

// Fold types based on finalizer behavior. Note that finalizer characteristics
// align with trace behavior, i.e., destructors are virtual when trace methods
// are and vice versa.
template <typename T, typename ParentMostGarbageCollectedType>
struct GCInfoFolding {
  static constexpr bool kHasVirtualDestructorAtBase =
      std::has_virtual_destructor<ParentMostGarbageCollectedType>::value;
  static constexpr bool kBothTypesAreTriviallyDestructible =
      std::is_trivially_destructible<ParentMostGarbageCollectedType>::value &&
      std::is_trivially_destructible<T>::value;
  static constexpr bool kHasCustomFinalizerDispatchAtBase =
      internal::HasFinalizeGarbageCollectedObject<
          ParentMostGarbageCollectedType>::value;
#ifdef CPPGC_SUPPORTS_OBJECT_NAMES
  static constexpr bool kWantsDetailedObjectNames = true;
#else   // !CPPGC_SUPPORTS_OBJECT_NAMES
  static constexpr bool kWantsDetailedObjectNames = false;
#endif  // !CPPGC_SUPPORTS_OBJECT_NAMES

  // Folding would regresses name resolution when deriving names from C++
  // class names as it would just folds a name to the base class name.
  using ResultType = std::conditional_t<(kHasVirtualDestructorAtBase ||
                                         kBothTypesAreTriviallyDestructible ||
                                         kHasCustomFinalizerDispatchAtBase) &&
                                            !kWantsDetailedObjectNames,
                                        ParentMostGarbageCollectedType, T>;
};

// Trait determines how the garbage collector treats objects wrt. to traversing,
// finalization, and naming.
template <typename T>
struct GCInfoTrait final {
  V8_INLINE static GCInfoIndex Index() {
    static_assert(sizeof(T), "T must be fully defined");
    static std::atomic<GCInfoIndex>
        registered_index;  // Uses zero initialization.
    const GCInfoIndex index = registered_index.load(std::memory_order_acquire);
    return index ? index
                 : EnsureGCInfoIndexTrait::EnsureIndex<T>(registered_index);
  }
};

}  // namespace internal
}  // namespace cppgc

#endif  // INCLUDE_CPPGC_INTERNAL_GC_INFO_H_
