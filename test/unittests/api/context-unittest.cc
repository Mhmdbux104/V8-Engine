// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/libplatform/libplatform.h"
#include "include/v8-context.h"
#include "include/v8-data.h"
#include "include/v8-isolate.h"
#include "include/v8-local-handle.h"
#include "include/v8-value.h"
#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace v8 {

using ContextTest = TestWithIsolate;

TEST_F(ContextTest, HasTemplateLiteralObjectBasic) {
  Local<Context> context = Context::New(isolate());
  Context::Scope scope(context);
  ASSERT_FALSE(context->HasTemplateLiteralObject(Number::New(isolate(), 1)));
  ASSERT_FALSE(context->HasTemplateLiteralObject(String::Empty(isolate())));
  ASSERT_FALSE(context->HasTemplateLiteralObject(Array::New(isolate(), 10)));
}

TEST_F(ContextTest, HasTemplateLiteralObject) {
  const char* source = R"(
     function ret(literal) {
       return literal;
     };
     ret`one_${'two'}_three`;
     )";
  const char* sourceForArray = "['one_', '_three']";

  Local<Context> context1 = Context::New(isolate());
  Local<Value> templateLiteral1;
  Local<Value> otherObject1;
  {
    Context::Scope scope(context1);
    templateLiteral1 = RunJS(source, context1);
    otherObject1 = RunJS(sourceForArray, context1);
  }
  Local<Value> templateLiteral2;
  Local<Context> context2 = Context::New(isolate());
  Local<Value> otherObject2;
  {
    Context::Scope scope(context2);
    templateLiteral2 = RunJS(source, context2);
    otherObject2 = RunJS(sourceForArray, context1);
  }
  ASSERT_TRUE(context1->HasTemplateLiteralObject(templateLiteral1));
  ASSERT_FALSE(context1->HasTemplateLiteralObject(templateLiteral2));

  ASSERT_FALSE(context2->HasTemplateLiteralObject(templateLiteral1));
  ASSERT_TRUE(context2->HasTemplateLiteralObject(templateLiteral2));

  // Nether otherObject is a template object
  ASSERT_FALSE(context1->HasTemplateLiteralObject(otherObject1));
  ASSERT_FALSE(context1->HasTemplateLiteralObject(otherObject2));
  ASSERT_FALSE(context2->HasTemplateLiteralObject(otherObject1));
  ASSERT_FALSE(context2->HasTemplateLiteralObject(otherObject2));
}

}  // namespace v8
