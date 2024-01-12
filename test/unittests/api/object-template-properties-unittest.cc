// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8-template.h"
#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

using ObjectTemplatePropertiesTest = v8::TestWithContext;

namespace v8 {

TEST_F(ObjectTemplatePropertiesTest, SetPropertiesAndInstantiate) {
  HandleScope scope(isolate());
  Local<ObjectTemplate> tpl = ObjectTemplate::New(isolate());

  const char* property_names[] = {"a", "b"};
  size_t property_name_lengths[] = {sizeof("a") - 1, sizeof("b") - 1};

  tpl->SetDataProperties(property_names, property_name_lengths, 0);

  MaybeLocal<Object> values[2];
  MaybeLocal<Object> instance = tpl->NewInstance(context(), values);
  EXPECT_FALSE(instance.IsEmpty());
}

}  // namespace v8
