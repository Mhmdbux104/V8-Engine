// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_ALLOCATION_H_
#define INCLUDE_CPPGC_ALLOCATION_H_

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <new>
#include <tuple>
#include <type_traits>
#include <utility>

#include "cppgc/custom-space.h"
#include "cppgc/internal/api-constants.h"
#include "cppgc/internal/gc-info.h"
#include "cppgc/type-traits.h"
#include "v8config.h"  // NOLINT(build/include_directory)

#if defined(__has_attribute)
#if __has_attribute(assume_aligned)
#define CPPGC_DEFAULT_ALIGNED \
  __attribute__((assume_aligned(api_constants::kDefaultAlignment)))
#define CPPGC_DOUBLE_WORD_ALIGNED \
  __attribute__((assume_aligned(2 * api_constants::kDefaultAlignment)))
#endif  // __has_attribute(assume_aligned)
#endif  // defined(__has_attribute)

#if !defined(CPPGC_DEFAULT_ALIGNED)
#define CPPGC_DEFAULT_ALIGNED
#endif

#if !defined(CPPGC_DOUBLE_WORD_ALIGNED)
#define CPPGC_DOUBLE_WORD_ALIGNED
#endif

namespace cppgc {

/**
 * AllocationHandle is used to allocate garbage-collected objects.
 */
class AllocationHandle;

namespace internal {

// Similar to C++17 std::align_val_t;
enum class AlignVal : size_t {};

class V8_EXPORT MakeGarbageCollectedTraitInternal {
  template <size_t Value>
  static constexpr size_t RoundUp(size_t size) {
    return (size + (Value - 1)) & (-Value);
  }

 protected:
  static inline constexpr size_t ComputeAllocationSize(size_t requested_size) {
    return RoundUp<api_constants::kAllocationGranularity>(
        requested_size + api_constants::kHeapObjectHeaderSize);
  }

  static inline void MarkObjectAsFullyConstructed(const void* payload) {
    // See api_constants for an explanation of the constants.
    std::atomic<uint16_t>* atomic_mutable_bitfield =
        reinterpret_cast<std::atomic<uint16_t>*>(
            const_cast<uint16_t*>(reinterpret_cast<const uint16_t*>(
                reinterpret_cast<const uint8_t*>(payload) -
                api_constants::kFullyConstructedBitFieldOffsetFromPayload)));
    // It's safe to split use load+store here (instead of a read-modify-write
    // operation), since it's guaranteed that this 16-bit bitfield is only
    // modified by a single thread. This is cheaper in terms of code bloat (on
    // ARM) and performance.
    uint16_t value = atomic_mutable_bitfield->load(std::memory_order_relaxed);
    value |= api_constants::kFullyConstructedBitMask;
    atomic_mutable_bitfield->store(value, std::memory_order_release);
  }

  // Dispatch based on compile-time information.
  //
  // Default implementation is for a custom space with >`kDefaultAlignment` byte
  // alignment.
  template <typename GCInfoType, typename CustomSpace, size_t alignment>
  struct AllocationDispatcher final {
    static void* Invoke(AllocationHandle& handle, size_t size) {
      static_assert(std::is_base_of<CustomSpaceBase, CustomSpace>::value,
                    "Custom space must inherit from CustomSpaceBase.");
      static_assert(
          !CustomSpace::kSupportsCompaction,
          "Custom spaces that support compaction do not support allocating "
          "objects with non-default (i.e. word-sized) alignment.");
      return MakeGarbageCollectedTraitInternal::Allocate(
          handle, size, static_cast<AlignVal>(alignment),
          internal::GCInfoTrait<GCInfoType>::Index(), CustomSpace::kSpaceIndex);
    }
  };

  // Fast path for regular allocations for the default space with
  // `kDefaultAlignment` byte alignment.
  template <typename GCInfoType>
  struct AllocationDispatcher<GCInfoType, void,
                              api_constants::kDefaultAlignment>
      final {
    static void* Invoke(AllocationHandle& handle, size_t size) {
      return MakeGarbageCollectedTraitInternal::Allocate(
          handle, size, internal::GCInfoTrait<GCInfoType>::Index());
    }
  };

  // Default space with >`kDefaultAlignment` byte alignment.
  template <typename GCInfoType, size_t alignment>
  struct AllocationDispatcher<GCInfoType, void, alignment> final {
    static void* Invoke(AllocationHandle& handle, size_t size) {
      return MakeGarbageCollectedTraitInternal::Allocate(
          handle, size, static_cast<AlignVal>(alignment),
          internal::GCInfoTrait<GCInfoType>::Index());
    }
  };

  // Custom space with `kDefaultAlignment` byte alignment.
  template <typename GCInfoType, typename CustomSpace>
  struct AllocationDispatcher<GCInfoType, CustomSpace,
                              api_constants::kDefaultAlignment>
      final {
    static void* Invoke(AllocationHandle& handle, size_t size) {
      static_assert(std::is_base_of<CustomSpaceBase, CustomSpace>::value,
                    "Custom space must inherit from CustomSpaceBase.");
      return MakeGarbageCollectedTraitInternal::Allocate(
          handle, size, internal::GCInfoTrait<GCInfoType>::Index(),
          CustomSpace::kSpaceIndex);
    }
  };

  template <typename CustomSpace, typename... Ts>
  V8_INLINE static std::tuple<Ts*...> AllocateMany(
      AllocationHandle& handle, std::initializer_list<size_t> sizes,
      size_t total_size) {
    std::initializer_list<GCInfoIndex> indices{
        internal::GCInfoTrait<typename internal::GCInfoFolding<
            Ts, typename Ts::ParentMostGarbageCollectedType>::ResultType>::
            Index()...};
    std::array<void*, sizeof...(Ts)> results;

    if constexpr (std::is_same_v<CustomSpace, void>) {
      AllocateMany(handle, indices.begin(), sizes.begin(), sizeof...(Ts),
                   total_size, results.data());
    } else {
      AllocateMany(handle, CustomSpace::kSpaceIndex, indices.begin(),
                   sizes.begin(), sizeof...(Ts), total_size, results.data());
    }

    return ConvertToTuple<Ts...>(results,
                                 std::make_index_sequence<sizeof...(Ts)>{});
  }

 private:
  template <typename... Ts, size_t... Is>
  V8_INLINE static std::tuple<Ts*...> ConvertToTuple(
      const std::array<void*, sizeof...(Is)>& array,
      std::index_sequence<Is...>) {
    return std::tuple<Ts*...>{static_cast<Ts*>(array[Is])...};
  }

  static void* CPPGC_DEFAULT_ALIGNED Allocate(cppgc::AllocationHandle&, size_t,
                                              GCInfoIndex);
  static void* CPPGC_DOUBLE_WORD_ALIGNED Allocate(cppgc::AllocationHandle&,
                                                  size_t, AlignVal,
                                                  GCInfoIndex);
  static void* CPPGC_DEFAULT_ALIGNED Allocate(cppgc::AllocationHandle&, size_t,
                                              GCInfoIndex, CustomSpaceIndex);
  static void* CPPGC_DOUBLE_WORD_ALIGNED Allocate(cppgc::AllocationHandle&,
                                                  size_t, AlignVal, GCInfoIndex,
                                                  CustomSpaceIndex);
  static void AllocateMany(cppgc::AllocationHandle&, const GCInfoIndex*,
                           const size_t*, size_t, size_t, void**);
  static void AllocateMany(cppgc::AllocationHandle&, CustomSpaceIndex,
                           const GCInfoIndex*, const size_t*, size_t, size_t,
                           void**);

  friend class HeapObjectHeader;
};

}  // namespace internal

/**
 * Base trait that provides utilities for advancers users that have custom
 * allocation needs (e.g., overriding size). It's expected that users override
 * MakeGarbageCollectedTrait (see below) and inherit from
 * MakeGarbageCollectedTraitBase and make use of the low-level primitives
 * offered to allocate and construct an object.
 */
template <typename T>
class MakeGarbageCollectedTraitBase
    : private internal::MakeGarbageCollectedTraitInternal {
 private:
  static_assert(internal::IsGarbageCollectedType<T>::value,
                "T needs to be a garbage collected object");
  static_assert(!IsGarbageCollectedWithMixinTypeV<T> ||
                    sizeof(T) <=
                        internal::api_constants::kLargeObjectSizeThreshold,
                "GarbageCollectedMixin may not be a large object");

 protected:
  /**
   * Allocates memory for an object of type T.
   *
   * \param handle AllocationHandle identifying the heap to allocate the object
   *   on.
   * \param size The size that should be reserved for the object.
   * \returns the memory to construct an object of type T on.
   */
  V8_INLINE static void* Allocate(AllocationHandle& handle, size_t size) {
    static_assert(
        std::is_base_of<typename T::ParentMostGarbageCollectedType, T>::value,
        "U of GarbageCollected<U> must be a base of T. Check "
        "GarbageCollected<T> base class inheritance.");
    static constexpr size_t kWantedAlignment =
        alignof(T) < internal::api_constants::kDefaultAlignment
            ? internal::api_constants::kDefaultAlignment
            : alignof(T);
    static_assert(
        kWantedAlignment <= internal::api_constants::kMaxSupportedAlignment,
        "Requested alignment larger than alignof(std::max_align_t) bytes. "
        "Please file a bug to possibly get this restriction lifted.");
    return AllocationDispatcher<
        typename internal::GCInfoFolding<
            T, typename T::ParentMostGarbageCollectedType>::ResultType,
        typename SpaceTrait<T>::Space, kWantedAlignment>::Invoke(handle, size);
  }

  /**
   * Marks an object as fully constructed, resulting in precise handling by the
   * garbage collector.
   *
   * \param payload The base pointer the object is allocated at.
   */
  V8_INLINE static void MarkObjectAsFullyConstructed(const void* payload) {
    internal::MakeGarbageCollectedTraitInternal::MarkObjectAsFullyConstructed(
        payload);
  }
};

/**
 * Passed to MakeGarbageCollected to specify how many bytes should be appended
 * to the allocated object.
 *
 * Example:
 * \code
 * class InlinedArray final : public GarbageCollected<InlinedArray> {
 *  public:
 *   explicit InlinedArray(size_t bytes) : size(bytes), byte_array(this + 1) {}
 *   void Trace(Visitor*) const {}

 *   size_t size;
 *   char* byte_array;
 * };
 *
 * auto* inlined_array = MakeGarbageCollected<InlinedArray(
 *    GetAllocationHandle(), AdditionalBytes(4), 4);
 * for (size_t i = 0; i < 4; i++) {
 *   Process(inlined_array->byte_array[i]);
 * }
 * \endcode
 */
struct AdditionalBytes {
  constexpr explicit AdditionalBytes(size_t bytes) : value(bytes) {}
  const size_t value;
};

/**
 * Default trait class that specifies how to construct an object of type T.
 * Advanced users may override how an object is constructed using the utilities
 * that are provided through MakeGarbageCollectedTraitBase.
 *
 * Any trait overriding construction must
 * - allocate through `MakeGarbageCollectedTraitBase<T>::Allocate`;
 * - mark the object as fully constructed using
 *   `MakeGarbageCollectedTraitBase<T>::MarkObjectAsFullyConstructed`;
 */
template <typename T>
class MakeGarbageCollectedTrait : public MakeGarbageCollectedTraitBase<T> {
 public:
  template <typename... Args>
  static T* Call(AllocationHandle& handle, Args&&... args) {
    void* memory =
        MakeGarbageCollectedTraitBase<T>::Allocate(handle, sizeof(T));
    T* object = ::new (memory) T(std::forward<Args>(args)...);
    MakeGarbageCollectedTraitBase<T>::MarkObjectAsFullyConstructed(object);
    return object;
  }

  template <typename... Args>
  static T* Call(AllocationHandle& handle, AdditionalBytes additional_bytes,
                 Args&&... args) {
    void* memory = MakeGarbageCollectedTraitBase<T>::Allocate(
        handle, sizeof(T) + additional_bytes.value);
    T* object = ::new (memory) T(std::forward<Args>(args)...);
    MakeGarbageCollectedTraitBase<T>::MarkObjectAsFullyConstructed(object);
    return object;
  }
};

namespace internal {
template <typename... Ts>
class MakeGarbageCollectedTraitForMany final
    : MakeGarbageCollectedTraitInternal {
  template <typename Tuple>
  using FirstTupleElement = decltype(std::get<0>(std::declval<Tuple>()));

  // Use C++98-style metafunctions with std::conjunction to get short circuiting
  // semantics.
  template <typename T>
  struct IsAdditionalBytes
      : std::is_same<std::remove_cv_t<std::remove_reference_t<T>>,
                     AdditionalBytes> {};

  template <typename Tuple>
  struct IsFirstTupleElementAdditionalBytes
      : IsAdditionalBytes<FirstTupleElement<Tuple>> {};

  template <typename Tuple>
  static constexpr bool IsFirstTupleElementAdditionalBytesV =
      std::conjunction_v<std::bool_constant<(std::tuple_size_v<Tuple> > 0)>,
                         IsFirstTupleElementAdditionalBytes<Tuple>>;

  template <typename T, typename... ArgTuples>
  V8_INLINE static constexpr size_t GetSizeForType(
      const std::tuple<ArgTuples...>& args) {
    using Tuple = std::tuple<ArgTuples...>;
    if constexpr (IsFirstTupleElementAdditionalBytesV<Tuple>) {
      return ComputeAllocationSize(sizeof(T) + std::get<0>(args).value);
    } else {
      return ComputeAllocationSize(sizeof(T));
    }
  }

  template <typename T, typename... ArgTuples, size_t... I>
  V8_INLINE static T* InitializeInPlace(T* address,
                                        std::tuple<ArgTuples...>&& args,
                                        std::index_sequence<I...>) {
    T* result = ::new (address) T(std::get<I>(std::move(args))...);
    MarkObjectAsFullyConstructed(result);
    return result;
  }

  template <typename T, typename AdditionalBytesT, typename... ArgTuples,
            size_t I0, size_t... I,
            std::enable_if_t<IsAdditionalBytes<AdditionalBytesT>::value,
                             void*> = nullptr>
  V8_INLINE static T* InitializeInPlace(
      T* address, std::tuple<AdditionalBytesT, ArgTuples...>&& args,
      std::index_sequence<I0, I...>) {
    T* result = ::new (address) T(std::get<I>(std::move(args))...);
    MarkObjectAsFullyConstructed(result);
    return result;
  }

  template <typename T, typename... ArgTuples, size_t... I>
  V8_INLINE static T* InitializeInPlace(T* address,
                                        const std::tuple<ArgTuples...>& args,
                                        std::index_sequence<I...>) {
    T* result = ::new (address) T(std::get<I>(args)...);
    MarkObjectAsFullyConstructed(result);
    return result;
  }

  template <typename T, typename AdditionalBytesT, typename... ArgTuples,
            size_t I0, size_t... I,
            std::enable_if_t<IsAdditionalBytes<AdditionalBytesT>::value,
                             void*> = nullptr>
  V8_INLINE static T* InitializeInPlace(
      T* address, const std::tuple<AdditionalBytesT, ArgTuples...>& args,
      std::index_sequence<I0, I...>) {
    T* result = ::new (address) T(std::get<I>(args)...);
    MarkObjectAsFullyConstructed(result);
    return result;
  }

  template <typename... ArgTuples, size_t... Is>
  V8_INLINE static void InitializeAllObjectsInPlace(std::index_sequence<Is...>,
                                                    std::tuple<Ts*...>& results,
                                                    ArgTuples&&... arg_tuples) {
    (..., InitializeInPlace<Ts>(
              std::get<Is>(results), std::forward<ArgTuples>(arg_tuples),
              std::make_index_sequence<std::tuple_size_v<ArgTuples>>{}));
  }

 public:
  template <typename... ArgTuples>
  V8_INLINE static std::tuple<Ts*...> Call(AllocationHandle& handle,
                                           ArgTuples&&... arg_tuples) {
    // Use common_type_t to make sure space is the same for all types. This is
    // based on the requirement that the CustomSpace hierarchy depth is 1 (i.e.,
    // each CustomSpace inherits only from CustomSpace<>).
    using Space = std::common_type_t<typename SpaceTrait<Ts>::Space...>;
    // First, allocate the underlying storage for all the objects. This involves
    // object header creation.
    std::initializer_list<size_t> sizes{GetSizeForType<Ts>(arg_tuples)...};
    const size_t total_size = (GetSizeForType<Ts>(arg_tuples) + ...);
    auto results = AllocateMany<Space, Ts...>(handle, sizes, total_size);
    // Then, call the constructors for each of the objects and mark objects as
    // constructed.
    InitializeAllObjectsInPlace(std::make_index_sequence<sizeof...(Ts)>{},
                                results,
                                std::forward<ArgTuples>(arg_tuples)...);
    return results;
  }
};
}  // namespace internal

/**
 * Allows users to specify a post-construction callback for specific types. The
 * callback is invoked on the instance of type T right after it has been
 * constructed. This can be useful when the callback requires a
 * fully-constructed object to be able to dispatch to virtual methods.
 */
template <typename T, typename = void>
struct PostConstructionCallbackTrait {
  static void Call(T*) {}
};

namespace internal {
template <typename... Ts, size_t... Is>
void PostConstructionCallbackMany(const std::tuple<Ts*...>& ptrs,
                                  std::index_sequence<Is...>) {
  (..., PostConstructionCallbackTrait<Ts>::Call(std::get<Is>(ptrs)));
}
}  // namespace internal

/**
 * Constructs a managed object of type T where T transitively inherits from
 * GarbageCollected.
 *
 * \param args List of arguments with which an instance of T will be
 *   constructed.
 * \returns an instance of type T.
 */
template <typename T, typename... Args>
V8_INLINE T* MakeGarbageCollected(AllocationHandle& handle, Args&&... args) {
  T* object =
      MakeGarbageCollectedTrait<T>::Call(handle, std::forward<Args>(args)...);
  PostConstructionCallbackTrait<T>::Call(object);
  return object;
}

/**
 * Constructs a managed object of type T where T transitively inherits from
 * GarbageCollected. Created objects will have additional bytes appended to
 * it. Allocated memory would suffice for `sizeof(T) + additional_bytes`.
 *
 * \param additional_bytes Denotes how many bytes to append to T.
 * \param args List of arguments with which an instance of T will be
 *   constructed.
 * \returns an instance of type T.
 */
template <typename T, typename... Args>
V8_INLINE T* MakeGarbageCollected(AllocationHandle& handle,
                                  AdditionalBytes additional_bytes,
                                  Args&&... args) {
  T* object = MakeGarbageCollectedTrait<T>::Call(handle, additional_bytes,
                                                 std::forward<Args>(args)...);
  PostConstructionCallbackTrait<T>::Call(object);
  return object;
}

/**
 * Constructs a series of managed objects transitively inherited from
 * GarbageCollected. Arguments `arg_tuples` are tuples containing parameters
 * that are in-place passed to constructors of corresponding objects. Please
 * note that the resulting objects are not guaranteed to be located one after
 * another.
 *
 * Example usage:
 *   auto [gced1, gced2] =
 *     MakeGarbageCollectedFolded<GCed1, GCed2>(handle,
 *       std::forward_as_tuple(param1, param2),
 *       std::forward_as_tuple(param3, param4));
 *
 * \param arg_tuples std::tuple<...> of parameters be passed to the
 *   corresponding object constructor. If the first tuple element is of type
 *   AdditionalBytes, additional bytes will be appended to the coressponding
 *   allocated object.
 * \returns an instance of type T.
 */
template <typename... Ts, typename... ArgTuples>
V8_INLINE std::tuple<Ts*...> MakeGarbageCollectedFolded(
    AllocationHandle& handle, ArgTuples&&... arg_tuples) {
  static_assert(
      sizeof...(Ts) == sizeof...(ArgTuples),
      "The number of constructed types and argument tuples must match");
  static_assert(((alignof(ArgTuples) <=
                  internal::api_constants::kAllocationGranularity) &&
                 ...),
                "Folded allocations with overaligned types are not supported");
  auto result = internal::MakeGarbageCollectedTraitForMany<Ts...>::Call(
      handle, std::forward<ArgTuples>(arg_tuples)...);
  internal::PostConstructionCallbackMany(
      result, std::make_index_sequence<sizeof...(Ts)>{});
  return result;
}

}  // namespace cppgc

#undef CPPGC_DEFAULT_ALIGNED
#undef CPPGC_DOUBLE_WORD_ALIGNED

#endif  // INCLUDE_CPPGC_ALLOCATION_H_
