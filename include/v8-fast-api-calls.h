// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * This file provides additional API on top of the default one for making
 * API calls, which come from embedder C++ functions. The functions are being
 * called directly from optimized code, doing all the necessary typechecks
 * in the compiler itself, instead of on the embedder side. Hence the "fast"
 * in the name. Example usage might look like:
 * \code
 *    namespace v8 {
 *    class GetWrapperTypeInfoHelper<CustomEmbedderType> {
 *     public:
 *      // Returns a pointer to a structure which can be used for
 *      // identity-checking when doing an instanceOf check for a
 *      // custom embedder type.
 *      static constexpr void* Get() { return [...]; }
 *    };
 *    }  // namespace v8
 *
 *    template <typename R, typename... Args>
 *    class V8CFunction<R (*)(Args...)> {
 *     public:
 *      // The constants kV8EmbedderWrapperTypeIndex and
 *      // kV8EmbedderWrapperObjectIndex describe the offsets for the type info
 *      // struct (the one returned by GetWrapperTypeInfoHelper::Get) and the
 *      // native object, when expressed as internal field indices within a
 * JSObject. static v8::CFunction Make(R (*func)(Args...)) { return
 * v8::CFunction::Make<R, Args...>(reinterpret_cast<const void*>(func),
 *                                               kV8EmbedderWrapperTypeIndex,
 *                                               kV8EmbedderWrapperObjectIndex);
 *      }
 *    };
 *
 *    template <typename F>
 *    v8::CFunction MakeV8CFunction(F* func) {
 *      return V8CFunction<F*>::Make(func);
 *    }
 *
 *    void FastCMethod(CustomEmbedderType* receiver, int param, [...]);
 *
 *    v8::FunctionTemplate::New(isolate, SlowCallback, data,
 *                              signature, length, constructor_behavior
 *                              side_effect_type,
 * &MakeV8CFunction(FastCMethod)); \endcode
 *
 * Currently only void return types are supported.
 * Currently supported argument types:
 *  - pointer to an embedder type
 *  - void
 *  - bool
 *  - int32_t
 *  - uint32_t
 * To be supported types:
 *  - int64_t
 *  - uint64_t
 *  - float32_t
 *  - float64_t
 *  - arrays of C types
 *  - arrays of embedder types
 */

#ifndef INCLUDE_V8_FAST_API_CALLS_H_
#define INCLUDE_V8_FAST_API_CALLS_H_

#include <stddef.h>
#include <stdint.h>

#include "v8config.h"  // NOLINT(build/include)

namespace v8 {

class CTypeInfo {
 public:
  enum class Type : char {
    kVoid,
    kBool,
    kInt32,
    kUint32,
    kInt64,
    kUint64,
    kFloat32,
    kFloat64,
    kCPointer,
  };

  enum ArgFlags : char {
    None = 0,
    IsArrayBit = 1 << 0,   // This argument is first in an array of values.
    IsStrictBit = 1 << 1,  // Type conversions may not be performed.
  };

  static CTypeInfo FromWrapperType(const void* wrapper_type_info,
                                   ArgFlags flags = ArgFlags::None) {
    uintptr_t wrapper_type_info_ptr =
        reinterpret_cast<uintptr_t>(wrapper_type_info);
    // Check that the lower kIsWrapperTypeBit bits are 0's.
    CHECK_EQ(
        wrapper_type_info_ptr & ~(static_cast<uintptr_t>(~0)
                                  << static_cast<uintptr_t>(kIsWrapperTypeBit)),
        0);
    return CTypeInfo(wrapper_type_info_ptr | flags | kIsWrapperTypeBit);
  }

  static constexpr CTypeInfo FromCType(Type ctype,
                                       ArgFlags flags = ArgFlags::None) {
    // ctype cannot be Type::kCPointer.
    return CTypeInfo(
        ((static_cast<uintptr_t>(ctype) << kTypeOffset) & kTypeMask) | flags);
  }

  const void* GetWrapperInfo() const;

  constexpr Type GetType() const {
    if (payload_ & kIsWrapperTypeBit) {
      return Type::kCPointer;
    }
    return static_cast<Type>((payload_ & kTypeMask) >> kTypeOffset);
  }

  constexpr bool IsArray() const { return payload_ & ArgFlags::IsArrayBit; }
  constexpr bool IsStrict() const { return payload_ & ArgFlags::IsStrictBit; }

 private:
  explicit constexpr CTypeInfo(uintptr_t payload) : payload_(payload) {}

  // That must be the last bit after ArgFlags.
  static constexpr uintptr_t kIsWrapperTypeBit = 1 << 2;
  static constexpr uintptr_t kWrapperTypeInfoMask = static_cast<uintptr_t>(~0)
                                                    << 3;

  static constexpr unsigned int kTypeOffset = kIsWrapperTypeBit;
  static constexpr unsigned int kTypeSize = 8 - kTypeOffset;
  static constexpr uintptr_t kTypeMask =
      (~(static_cast<uintptr_t>(~0) << kTypeSize)) << kTypeOffset;

  const uintptr_t payload_;
};

class CFunctionInfo {
 public:
  virtual const CTypeInfo& ReturnInfo() const = 0;
  virtual unsigned int ArgumentCount() const = 0;
  virtual const CTypeInfo* ArgumentInfo() const = 0;

  virtual int WrapperInfoIndex() const = 0;
  virtual int WrapperObjectIndex() const = 0;
};

template <typename T>
class GetWrapperTypeInfoHelper {
 public:
  static const void* Get() {
    static_assert(
        sizeof(T) != sizeof(T),
        "GetWrapperTypeInfoHelper must be specialized for this type.");
    return nullptr;
  }
};

namespace internal {

template <typename T>
struct GetCType {
  static_assert(sizeof(T) != sizeof(T), "Unsupported CType");
};

#define SPECIALIZE_GET_C_TYPE_FOR(ctype, ctypeinfo)            \
  template <>                                                  \
  struct GetCType<ctype> {                                     \
    static constexpr CTypeInfo Get() {                         \
      return CTypeInfo::FromCType(CTypeInfo::Type::ctypeinfo); \
    }                                                          \
  };

#define SUPPORTED_C_TYPES(V) \
  V(void, kVoid)             \
  V(bool, kBool)             \
  V(int32_t, kInt32)         \
  V(uint32_t, kUint32)       \
  V(int64_t, kInt64)         \
  V(uint64_t, kUint64)       \
  V(float, kFloat32)         \
  V(double, kFloat64)

SUPPORTED_C_TYPES(SPECIALIZE_GET_C_TYPE_FOR)

template <typename T, typename = void>
struct EnableIfHasWrapperTypeInfo {};

template <>
struct EnableIfHasWrapperTypeInfo<void> {};

template <typename T>
struct EnableIfHasWrapperTypeInfo<
    T, decltype(GetWrapperTypeInfoHelper<T>::Get(), void())> {
  typedef void type;
};

// T* where T is a primitive (array of primitives).
template <typename T, typename = void>
struct GetCTypePointerImpl {
  static constexpr CTypeInfo Get() {
    return CTypeInfo::FromCType(GetCType<T>::Get().GetType(),
                                CTypeInfo::IsArrayBit);
  }
};

// T* where T is an API object.
template <typename T>
struct GetCTypePointerImpl<T, typename EnableIfHasWrapperTypeInfo<T>::type> {
  static constexpr CTypeInfo Get() {
    return CTypeInfo::FromWrapperType(GetWrapperTypeInfoHelper<T>::Get());
  }
};

// T** where T is a primitive. Not allowed.
template <typename T, typename = void>
struct GetCTypePointerPointerImpl {
  static_assert(sizeof(T**) != sizeof(T**), "Unsupported type");
};

// T** where T is an API object (array of API objects).
template <typename T>
struct GetCTypePointerPointerImpl<
    T, typename EnableIfHasWrapperTypeInfo<T>::type> {
  static constexpr CTypeInfo Get() {
    return CTypeInfo::FromWrapperType(GetWrapperTypeInfoHelper<T>::Get(),
                                      CTypeInfo::IsArrayBit);
  }
};

template <typename T>
struct GetCType<T**> : public GetCTypePointerPointerImpl<T> {};

template <typename T>
struct GetCType<T*> : public GetCTypePointerImpl<T> {};

}  // namespace internal

template <typename R, typename... Args>
class CFunctionInfoImpl : public CFunctionInfo {
 public:
  CFunctionInfoImpl(int wrapper_info_index, int wrapper_object_index)
      : wrapper_info_index_(wrapper_info_index),
        wrapper_object_index_(wrapper_object_index),
        return_info_(i::GetCType<R>::Get()),
        arg_count_(sizeof...(Args)),
        arg_info_{i::GetCType<Args>::Get()...} {
    static_assert(i::GetCType<R>::Get().GetType() == CTypeInfo::Type::kVoid,
                  "Only void return types are currently supported.");
  }

  const CTypeInfo& ReturnInfo() const override { return return_info_; }
  unsigned int ArgumentCount() const override { return arg_count_; }
  const CTypeInfo* ArgumentInfo() const override { return arg_info_; }

  int WrapperInfoIndex() const override { return wrapper_info_index_; }
  int WrapperObjectIndex() const override { return wrapper_object_index_; }

 private:
  // These are internal fields on a V8 object where the embedder stores the
  // pointer to the wrapped object and the pointer to the object's type
  // information.
  const int wrapper_info_index_;
  const int wrapper_object_index_;

  CTypeInfo return_info_;
  const unsigned int arg_count_;
  CTypeInfo arg_info_[sizeof...(Args)];
};

class V8_EXPORT CFunction {
 public:
  constexpr CFunction() : address_(nullptr), type_info_(nullptr) {}

  const CTypeInfo& ReturnInfo() const { return type_info_->ReturnInfo(); }

  const CTypeInfo* ArgumentInfo() const { return type_info_->ArgumentInfo(); }

  unsigned int ArgumentCount() const { return type_info_->ArgumentCount(); }

  const void* GetAddress() const { return address_; }
  const CFunctionInfo* GetTypeInfo() const { return type_info_; }

  template <typename R, typename... Args>
  static CFunction Make(const void* func, int wrapper_info_index,
                        int wrapper_object_index) {
    static_assert(sizeof...(Args) <= kMaxArgumentsCount,
                  "Only up to kMaxArgumentsCount arguments are supported for "
                  "fast API calls.");
    return CFunction(func, GetCFunctionInfo<R, Args...>(wrapper_info_index,
                                                        wrapper_object_index));
  }

  // We currently support fast API calls with up to {kMaxArgumentsCount}
  // arguments.
  static constexpr int kMaxArgumentsCount = 10;

 private:
  const void* address_;
  const CFunctionInfo* type_info_;

  CFunction(const void* address, const CFunctionInfo* type_info);

  template <typename R, typename... Args>
  static CFunctionInfo* GetCFunctionInfo(int wrapper_info_index,
                                         int wrapper_object_index) {
    static CFunctionInfoImpl<R, Args...> instance(wrapper_info_index,
                                                  wrapper_object_index);
    return &instance;
  }
};

}  // namespace v8

#endif  // INCLUDE_V8_FAST_API_CALLS_H_
