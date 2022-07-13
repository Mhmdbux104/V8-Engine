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

using ContextTest = v8::TestWithIsolate;

TEST_F(ContextTest, HasTemplateLiteralObjectBasic) {
  v8::Local<v8::Context> context = v8::Context::New(isolate());
  v8::Context::Scope scope(context);
  ASSERT_FALSE(
      context->HasTemplateLiteralObject(v8::Number::New(isolate(), 1)));
  ASSERT_FALSE(context->HasTemplateLiteralObject(v8::String::Empty(isolate())));
  ASSERT_FALSE(
      context->HasTemplateLiteralObject(v8::Array::New(isolate(), 10)));
}

TEST_F(ContextTest, HasTemplateLiteralObject) {
  const char* source = R"(
    function ret(literal) {
      return literal;
    };
    ret`one_${'two'}_three`;
  )";
  const char* sourceForArray = R"(
    Object.freeze(
      Object.defineProperty(['one_', '_three'], 'raw', {
        value: ['asdf'],
        writeable: false,
        enumerable: false,
        configurable: false,
      })
    );
  )";

  v8::Local<v8::Context> context1 = v8::Context::New(isolate());
  v8::Local<v8::Value> templateLiteral1;
  v8::Local<v8::Value> otherObject1;
  {
    v8::Context::Scope scope(context1);
    templateLiteral1 = RunJS(context1, source);
    otherObject1 = RunJS(context1, sourceForArray);
  }
  v8::Local<v8::Value> templateLiteral2;
  v8::Local<v8::Context> context2 = v8::Context::New(isolate());
  v8::Local<v8::Value> otherObject2;
  {
    v8::Context::Scope scope(context2);
    templateLiteral2 = RunJS(context2, source);
    otherObject2 = RunJS(context2, sourceForArray);
  }
  ASSERT_TRUE(context1->HasTemplateLiteralObject(templateLiteral1));
  ASSERT_FALSE(context1->HasTemplateLiteralObject(templateLiteral2));

  ASSERT_FALSE(context2->HasTemplateLiteralObject(templateLiteral1));
  ASSERT_TRUE(context2->HasTemplateLiteralObject(templateLiteral2));

  // Neither otherObject is a template object
  ASSERT_FALSE(context1->HasTemplateLiteralObject(otherObject1));
  ASSERT_FALSE(context1->HasTemplateLiteralObject(otherObject2));
  ASSERT_FALSE(context2->HasTemplateLiteralObject(otherObject1));
  ASSERT_FALSE(context2->HasTemplateLiteralObject(otherObject2));
}
