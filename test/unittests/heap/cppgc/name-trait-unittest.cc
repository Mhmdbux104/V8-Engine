// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/internal/name-trait.h"

#include <string.h>

#include "src/base/build_config.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

class ClassWithoutName final {
 public:
  ClassWithoutName() = default;
};

class ClassWithName final : public NameProvider {
 public:
  explicit ClassWithName(const char* name) : name_(name) {}

  const char* GetName() const final { return name_; }

 private:
  const char* name_;
};

}  // namespace

TEST(NameTraitTest, InternalNamesHiddenInOfficialBuild) {
  // Use a runtime test instead of static_assert to allow local builds but block
  // enabling the feature accidentally through the waterfall.
  //
  // Do not include such type information in official builds to
  // (a) safe binary size on string literals, and
  // (b) avoid exposing internal types until it has been clarified whether
  //     exposing internals in DevTools is fine.
#if defined(OFFICIAL_BUILD)
  EXPECT_TRUE(NameProvider::HideInternalNames());
#endif
}

TEST(NameTraitTest, DefaultName) {
  ClassWithoutName no_name;
  const char* name = NameTrait<ClassWithoutName>::GetName(&no_name).value;
  EXPECT_EQ(
      0,
      strcmp(name,
             NameProvider::HideInternalNames()
                 ? "InternalNode"
                 : "cppgc::internal::(anonymous namespace)::ClassWithoutName"));
}

TEST(NameTraitTest, CustomName) {
  ClassWithName with_name("CustomName");
  const char* name = NameTrait<ClassWithName>::GetName(&with_name).value;
  EXPECT_EQ(0, strcmp(name, "CustomName"));
}

}  // namespace internal
}  // namespace cppgc
