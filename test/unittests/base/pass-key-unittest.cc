// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/pass-key.h"

#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace v8 {
namespace base {
namespace {

class Manager;

// May not be created without a PassKey.
class Restricted {
 public:
  explicit Restricted(PassKey<Manager> pass_key) {}
};

// May be created without a PassKey.
class NonRestricted {
 public:
  // May not be called without a PassKey.
  int ReturnValue(PassKey<Manager> pass_key, int value) { return value; }
};

class Manager {
 public:
  bool CreateRestrictedAndReturn() {
    Restricted inline_pass_key((PassKey<Manager>()));

    PassKey<Manager> pass_key;
    Restricted variable_pass_key(pass_key);
    return true;
  }

  int ReturnValue(int value) {
    NonRestricted non_restricted;
    return non_restricted.ReturnValue(PassKey<Manager>(), value);
  }
};

// Test instance creation that require a Passkey.
TEST(PassKeyTest, ExplicitConstruction) {
  Manager manager;
  CHECK(manager.CreateRestrictedAndReturn());
}

// Test method calls that require a Passkey.
TEST(PassKeyTest, MethodCall) {
  int value = 42;
  Manager manager;
  CHECK_EQ(value, manager.ReturnValue(value));
}

}  // namespace
}  // namespace base
}  // namespace v8
