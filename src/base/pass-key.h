// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_PASS_KEY_H_
#define V8_BASE_PASS_KEY_H_

namespace v8 {
namespace base {

// base::PassKey can be used to restrict access to functions to an authorized
// caller. The primary use case is restricting the construction of an object in
// situations where the constructor needs to be public, which may be the case
// if the object must be constructed through the Factory.
//
// For example, to limit the creation of 'Foo' to the 'Manager' class:
//
//  class Foo {
//   public:
//    Foo(base::PassKey<Manager>);
//  };
//
//  class Manager {
//   public:
//    Manager() : foo_(base::PassKey<Manager>()) {}
//
//   private:
//    Foo foo_;
//  };
//
// In the above example, the 'Foo' constructor requires an instance of
// base::PassKey<Manager>. Only Manager is allowed to create such instances,
// making the constructor unusable elsewhere.
template <typename T>
class PassKey {
 private:
  // Marked explicit to disallow creation by empty initializer lists.
  explicit PassKey() = default;  // NOLINT(runtime/explicit)

  friend T;
};

}  // namespace base
}  // namespace v8

#endif  // V8_BASE_PASS_KEY_H_
