// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_CONTEXTUAL_H_
#define V8_BASE_CONTEXTUAL_H_

#include <type_traits>

#include "src/base/macros.h"
#include "src/base/platform/platform.h"

namespace v8::base {

// {ContextualVariable} provides a clean alternative to a global variable.
// The contextual variable is mutable, and supports managing the value of
// a variable in a well-nested fashion via the {Scope} class.
// {ContextualVariable} only stores a pointer to the current value, which
// is stored in a {Scope} object. The most recent value can be retrieved
// via Get(). Because only {Scope} has actual storage, there must be at
// least one active {Scope} (i.e. in a surrounding C++ scope), whenever Get()
// is called.
// Note that contextual variables must only be used from the same thread,
// i.e. {Scope} and Get() have to be in the same thread.
template <class Derived, class VarType>
class V8_EXPORT_PRIVATE ContextualVariable {
 public:
  // A {Scope} contains a new object of type {VarType} and gives
  // ContextualVariable::Get() access to it. Upon destruction, the contextual
  // variable is restored to the state before the {Scope} was created. Scopes
  // have to follow a stack discipline:  A {Scope} has to be destructed before
  // any older scope is destructed.
  class V8_NODISCARD Scope {
   public:
#if defined(USING_V8_SHARED)
    explicit Scope(VarType initial_value);
    ~Scope();
#else
    explicit Scope(VarType initial_value)
        : value_(std::move(initial_value)), previous_(top_) {
      top_ = this;
    }
    ~Scope() {
      // Ensure stack discipline.
      DCHECK_EQ(this, top_);
      top_ = previous_;
    }
#endif

    template <class... Args>
    explicit Scope(Args&&... args)
        : Scope(VarType{std::forward<Args>(args)...}) {}
    Scope(const Scope&) = delete;
    Scope& operator=(const Scope&) = delete;

    VarType& Value() { return value_; }

   private:
    VarType value_;
    Scope* previous_;

    static_assert(std::is_base_of<ContextualVariable, Derived>::value,
                  "Curiously Recurring Template Pattern");

    DISALLOW_NEW_AND_DELETE()
  };

#if defined(USING_V8_SHARED)
  static VarType& Get();
#else
  // Access the most recent active {Scope}. There has to be an active {Scope}
  // for this contextual variable.
  static VarType& Get() {
    DCHECK_NOT_NULL(top_);
    return top_->Value();
  }
#endif

 private:
  inline static thread_local Scope* top_ = nullptr;

 public:
#if defined(USING_V8_SHARED)
  static bool HasScope();
#else
  static bool HasScope() { return top_ != nullptr; }
#endif
};

// Usage: DECLARE_CONTEXTUAL_VARIABLE(VarName, VarType)
#define DECLARE_CONTEXTUAL_VARIABLE(VarName, ...)                       \
  struct VarName : v8::base::ContextualVariable<VarName, __VA_ARGS__> { \
    using VarType = __VA_ARGS__;                                        \
  }

#define DEFINE_CONTEXTUAL_VARIABLE(VarName)

#define EXPORT_CONTEXTUAL_VARIABLE(VarName)                                    \
  namespace v8::base {                                                         \
  template V8_EXPORT_PRIVATE                                                   \
      ContextualVariable<VarName, typename VarName::VarType>::Scope::Scope(    \
          typename VarName::VarType);                                          \
  template V8_EXPORT_PRIVATE                                                   \
      ContextualVariable<VarName, typename VarName::VarType>::Scope::~Scope(); \
  template V8_EXPORT_PRIVATE typename VarName::VarType&                        \
  ContextualVariable<VarName, typename VarName::VarType>::Get();               \
  template V8_EXPORT_PRIVATE bool                                              \
  ContextualVariable<VarName, typename VarName::VarType>::HasScope();          \
  }

// By inheriting from {ContextualClass} a class can become a contextual variable
// of itself, which is very similar to a singleton.
template <class T>
using ContextualClass = ContextualVariable<T, T>;

}  // namespace v8::base

#endif  // V8_BASE_CONTEXTUAL_H_
