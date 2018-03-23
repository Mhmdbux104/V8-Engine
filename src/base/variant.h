// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_VARIANT_H_
#define V8_BASE_VARIANT_H_

#include <algorithm>

namespace v8 {
namespace base {

template <class... Ts>
struct Options {};

namespace detail {

enum class Variance { kContravariant, kInvariant };

template <class T, class Options, Variance variance, bool expect_found = true>
struct IndexOfTrait {};
template <class T, Variance variance, bool expect_found>
struct IndexOfTrait<T, Options<>, variance, expect_found> {
  static const int value = -1;
  static_assert(!expect_found, "type not found");
};
template <class T, class First, class... Rest, Variance variance,
          bool expect_found>
struct IndexOfTrait<T, Options<First, Rest...>, variance, expect_found> {
 private:
  static const int rec =
      IndexOfTrait<T, Options<Rest...>, variance, false>::value;
  static const bool found = variance == Variance::kContravariant
                                ? std::is_convertible<T, First>::value
                                : std::is_same<First, T>::value;

 public:
  static const int value = found ? 0 : rec != -1 ? 1 + rec : -1;
  static_assert(!std::is_const<First>::value, "const types are not supported");
  static_assert(!found || rec == -1, "type occurs twice");
  static_assert(!expect_found || value != -1, "type not found");
};

template <int i, class Options>
struct TypeAtTrait {
  using type = void;
};
template <int n, class First, class... Rest>
struct TypeAtTrait<n, Options<First, Rest...>> {
  using type = typename std::conditional<
      n == 0, First, typename TypeAtTrait<n - 1, Options<Rest...>>::type>::type;
};

}  // namespace detail

// {Variant} is a value type that can store one of several class types.
// It differs from std::variant or boost::variant in that the data is
// heap-allocated, allowing for recursive types. Also, {Variant} allows to
// specify a base class of all variants, which can be accessed directly.
template <class Options, class Base = void>
class Variant {};
template <class... Ts, class Base>
class Variant<Options<Ts...>, Base> {
 private:
  template <class T, detail::Variance variance>
  static const int index_of =
      detail::IndexOfTrait<T, Options<Ts...>, variance>::value;
  template <int i>
  using type_at = typename detail::TypeAtTrait<i, Options<Ts...>>::type;
  static const int size = sizeof...(Ts);

 public:
  Variant(Variant&& other) noexcept : var_nr_(other.var_nr_), ptr_(other.ptr_) {
    other.Clear();
  }
  Variant(const Variant& other) : var_nr_(other.var_nr_), ptr_(other.Clone()) {}

  // Initialize the variant from a member type.
  template <class T>
  Variant(T v)  // NOLINT(runtime/explicit)
      : var_nr_(index_of<T, detail::Variance::kContravariant>),
        ptr_(new type_at<index_of<T, detail::Variance::kContravariant>>(
            std::move(v))) {}

  // Initialize the variant from a compatible variant.
  // This realizes a strong kind of subtyping: A variant is compatible
  // if it has a subset of the possible types in any order, including implicit
  // conversions
  template <class O, class B>
  Variant(Variant<O, B> other)  // NOLINT(runtime/explicit)
      : Variant(std::move(other).TypeSwitch(ConstructFunctor())) {}

  Variant& operator=(const Variant& other) {
    if (this == &other) return *this;
    Base* copy = other.Clone();
    Destroy();
    var_nr_ = other.var_nr_;
    ptr_ = copy;
    return *this;
  }
  Variant& operator=(Variant&& other) {
    var_nr_ = other.var_nr_;
    ptr_ = other.ptr_;
    other.Clear();
    return *this;
  }
  ~Variant() { Destroy(); }

  template <bool enable = !std::is_same<Base, void>::value,
            class BaseRef = typename std::conditional<enable, Base, int>::type&>
  typename std::enable_if<enable, BaseRef>::type operator*() {
    return *ptr_;
  }
  template <bool enable = !std::is_same<Base, void>::value,
            class BaseRef = typename std::conditional<enable, Base, int>::type&>
  typename std::enable_if<enable, const BaseRef>::type operator*() const {
    return *ptr_;
  }
  Base* operator->() { return ptr_; }
  const Base* operator->() const { return ptr_; }

  template <class T,
            class = typename std::enable_if<!std::is_const<T>::value>::type>
  operator T*() {
    if (var_nr() != index_of<T, detail::Variance::kInvariant>) return nullptr;
    return static_cast<T*>(ptr_);
  }

  template <class T>
  operator const T*() const {
    if (var_nr() != index_of<T, detail::Variance::kInvariant>) return nullptr;
    return static_cast<const T*>(ptr_);
  }

  template <class T>
  T& As() {
    return *static_cast<T*>(*this);
  }

  template <class T>
  const T& As() const {
    return *static_cast<const T*>(*this);
  }

  template <class T>
  T As() && {
    return std::move(*static_cast<T*>(*this));
  }

  template <class T>
  bool Is() const {
    return var_nr() == index_of<T, detail::Variance::kInvariant>;
  }

  template <class F, int i = 0>
  auto TypeSwitch(F&& f) & -> decltype(f(std::declval<type_at<0>>())) {
    if (i == var_nr()) return f(*static_cast<type_at<i>*>(*this));
    return TypeSwitch<F, std::min(size - 1, i + 1)>(std::forward<F>(f));
  }

  template <class F, int i = 0>
  auto TypeSwitch(F&& f) const
      -> decltype(f(std::declval<const type_at<0>>())) {
    if (i == var_nr()) return f(*static_cast<const type_at<i>*>(*this));
    return TypeSwitch<F, std::min(size - 1, i + 1)>(std::forward<F>(f));
  }

  template <class F, int i = 0>
  auto TypeSwitch(F&& f) && -> decltype(f(std::declval<type_at<0>&&>())) {
    if (i == var_nr()) return f(std::move(*static_cast<type_at<i>*>(*this)));
    return std::move(*this).template TypeSwitch<F, std::min(size - 1, i + 1)>(
        std::forward<F>(f));
  }

 private:
  int var_nr() const {
    DCHECK_GE(var_nr_, 0);
    DCHECK_LT(var_nr_, size);
    return var_nr_;
  }
  struct CloneFunctor {
    template <class A>
    Base* operator()(const A& x) {
      return new A(x);
    }
  };
  Base* Clone() const { return TypeSwitch(CloneFunctor()); }
  struct DestroyFunctor {
    template <class A>
    void operator()(A& x) {
      delete &x;
    }
  };
  struct ConstructFunctor {
    template <class A>
    Variant operator()(A x) {
      return Variant{std::move(x)};
    }
  };
  template <bool virtual_destructor = std::has_virtual_destructor<Base>::value>
  typename std::enable_if<virtual_destructor>::type Destroy() {
    if (ptr_) {
      delete ptr_;
      Clear();
    }
  }
  template <bool virtual_destructor = std::has_virtual_destructor<Base>::value>
  typename std::enable_if<!virtual_destructor>::type Destroy() {
    if (ptr_) {
      TypeSwitch(DestroyFunctor());
      Clear();
    }
  }
  void Clear() {
    ptr_ = nullptr;
    var_nr_ = -1;
  }

 private:
  int var_nr_;
  Base* ptr_;
};

}  // namespace base
}  // namespace v8

#endif  // V8_BASE_VARIANT_H_
