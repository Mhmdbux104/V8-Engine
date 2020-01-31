// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_FAST_API_CALLS_H_
#define INCLUDE_V8_FAST_API_CALLS_H_

#include <stddef.h>
#include <stdint.h>

namespace v8 {

enum class CFunctionType : uint8_t {
  kVoid,
  kBool,
  kInt32,
  kUint32,
  kInt64,
  kUint64,
  kFloat32,
  kFloat64,
  kApiPointer,
};

template <typename T>
struct GetCType;
template <typename T>
struct GetCType<T*> {
  static constexpr CFunctionType value = CFunctionType::kApiPointer;
};
template <>
struct GetCType<void> {
  static constexpr CFunctionType value = CFunctionType::kVoid;
};
template <>
struct GetCType<bool> {
  static constexpr CFunctionType value = CFunctionType::kBool;
};
template <>
struct GetCType<int32_t> {
  static constexpr CFunctionType value = CFunctionType::kInt32;
};
template <>
struct GetCType<uint32_t> {
  static constexpr CFunctionType value = CFunctionType::kUint32;
};
template <>
struct GetCType<int64_t> {
  static constexpr CFunctionType value = CFunctionType::kInt64;
};
template <>
struct GetCType<uint64_t> {
  static constexpr CFunctionType value = CFunctionType::kUint64;
};
template <>
struct GetCType<float> {
  static constexpr CFunctionType value = CFunctionType::kFloat32;
};
template <>
struct GetCType<double> {
  static constexpr CFunctionType value = CFunctionType::kFloat64;
};

class CFunction {
 public:
  class TypeInfo {
   public:
    virtual CFunctionType ReturnType() const = 0;
    virtual CFunctionType ArgumentType(size_t index) const = 0;
    virtual unsigned int ArgumentCount() const = 0;
  };

  constexpr CFunction() : address_(nullptr), type_info_(nullptr) {}

  template <class Func>
  static CFunction Make(const Func* function) {
    return CFunction(reinterpret_cast<const void*>(function),
                     TypeInfoInstance<Func>::Get());
  }

  const void* GetAddress() const { return address_; }
  const TypeInfo* GetTypeInfo() const { return type_info_; }
  CFunctionType ReturnType() const { return type_info_->ReturnType(); }
  CFunctionType ArgumentType(size_t index) const {
    return type_info_->ArgumentType(index);
  }
  unsigned int ArgumentCount() const { return type_info_->ArgumentCount(); }

 private:
  template <class F>
  class TypeInfoInstance {
    static_assert(sizeof(F) != sizeof(F),
                  "CFunction must be created from a function pointer.");
  };

  template <typename R, typename... Args>
  class TypeInfoInstance<R(Args...)> : public TypeInfo {
   public:
    static TypeInfoInstance* Get() {
      static TypeInfoInstance instance;
      return &instance;
    }
    CFunctionType ReturnType() const override {
      static_assert(GetCType<R>::value != CFunctionType::kApiPointer,
                    "Api pointers are not supported as return types.");
      return GetCType<R>::value;
    }
    CFunctionType ArgumentType(size_t index) const override {
      constexpr CFunctionType arg_types[] = {GetCType<Args>::value...};
      return arg_types[index];
    }
    unsigned int ArgumentCount() const override {
      return static_cast<unsigned int>(sizeof...(Args));
    }

   private:
    TypeInfoInstance() = default;
  };

  constexpr CFunction(const void* address, const TypeInfo* type_info)
      : address_(address), type_info_(type_info) {}
  const void* address_;
  const TypeInfo* type_info_;
};

}  // namespace v8

#endif  // INCLUDE_V8_FAST_API_CALLS_H_
