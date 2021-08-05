// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8.h"
#include "src/api/api.h"
#include "src/objects/objects-inl.h"
#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace v8 {
namespace {

using ObjectTest = TestWithContext;

void accessor_name_getter_callback(Local<Name>,
                                   const PropertyCallbackInfo<Value>&) {}

TEST_F(ObjectTest, SetAccessorWhenUnconfigurablePropAlreadyDefined) {
  TryCatch try_catch(isolate());

  Local<Object> global = context()->Global();
  Local<String> property_name = String::NewFromUtf8Literal(isolate(), "foo");

  PropertyDescriptor prop_desc;
  prop_desc.set_configurable(false);
  global->DefineProperty(context(), property_name, prop_desc).ToChecked();

  Maybe<bool> result = global->SetAccessor(context(), property_name,
                                           accessor_name_getter_callback);
  ASSERT_TRUE(result.IsJust());
  ASSERT_FALSE(result.FromJust());
  ASSERT_FALSE(try_catch.HasCaught());
}

using LapContextTest = TestWithIsolate;

TEST_F(LapContextTest, CurrentContextInLazyAccessorOnPrototype) {
  // The receiver object is created in |receiver_context|, but its prototype
  // object is created in |prototype_context|, and the property is accessed
  // from |caller_context|.
  Local<Context> receiver_context = Context::New(isolate());
  Local<Context> prototype_context = Context::New(isolate());
  Local<Context> caller_context = Context::New(isolate());

  static int call_count;  // The number of calls of the accessor callback.
  call_count = 0;

  Local<FunctionTemplate> function_template = FunctionTemplate::New(isolate());
  Local<Signature> signature = Signature::New(isolate(), function_template);
  Local<String> property_key =
      String::NewFromUtf8Literal(isolate(), "property");
  Local<FunctionTemplate> get_or_set = FunctionTemplate::New(
      isolate(),
      [](const FunctionCallbackInfo<Value>& info) {
        ++call_count;
        Local<Context> prototype_context = *reinterpret_cast<Local<Context>*>(
            info.Data().As<External>()->Value());
        EXPECT_EQ(prototype_context, info.GetIsolate()->GetCurrentContext());
      },
      External::New(isolate(), &prototype_context), signature);
  function_template->PrototypeTemplate()->SetAccessorProperty(
      property_key, get_or_set, get_or_set);

  // |object| is created in |receiver_context|, and |prototype| is created
  // in |prototype_context|.  And then, object.__proto__ = prototype.
  Local<Function> interface_for_receiver =
      function_template->GetFunction(receiver_context).ToLocalChecked();
  Local<Function> interface_for_prototype =
      function_template->GetFunction(prototype_context).ToLocalChecked();
  Local<String> prototype_key =
      String::NewFromUtf8Literal(isolate(), "prototype");
  Local<Object> prototype =
      interface_for_prototype->Get(caller_context, prototype_key)
          .ToLocalChecked()
          .As<Object>();
  Local<Object> object =
      interface_for_receiver->NewInstance(receiver_context).ToLocalChecked();
  object->SetPrototype(caller_context, prototype).ToChecked();
  EXPECT_EQ(receiver_context, object->GetCreationContext().ToLocalChecked());
  EXPECT_EQ(prototype_context,
            prototype->GetCreationContext().ToLocalChecked());

  EXPECT_EQ(0, call_count);
  object->Get(caller_context, property_key).ToLocalChecked();
  EXPECT_EQ(1, call_count);
  object->Set(caller_context, property_key, Null(isolate())).ToChecked();
  EXPECT_EQ(2, call_count);

  // Test with a compiled version.
  Local<String> object_key = String::NewFromUtf8Literal(isolate(), "object");
  caller_context->Global()->Set(caller_context, object_key, object).ToChecked();
  const char script[] =
      "function f() { object.property; object.property = 0; } "
      "%PrepareFunctionForOptimization(f); "
      "f(); f(); "
      "%OptimizeFunctionOnNextCall(f); "
      "f();";
  Context::Scope scope(caller_context);
  internal::FLAG_allow_natives_syntax = true;
  Script::Compile(caller_context, String::NewFromUtf8Literal(isolate(), script))
      .ToLocalChecked()
      ->Run(caller_context)
      .ToLocalChecked();
  EXPECT_EQ(8, call_count);
}

TEST_F(LapContextTest, CurrentContextInLazyAccessorOnPlatformObject) {
  Local<Context> receiver_context = Context::New(isolate());
  Local<Context> caller_context = Context::New(isolate());

  static int call_count;  // The number of calls of the accessor callback.
  call_count = 0;

  Local<FunctionTemplate> function_template = FunctionTemplate::New(isolate());
  Local<Signature> signature = Signature::New(isolate(), function_template);
  Local<String> property_key =
      String::NewFromUtf8Literal(isolate(), "property");
  Local<FunctionTemplate> get_or_set = FunctionTemplate::New(
      isolate(),
      [](const FunctionCallbackInfo<Value>& info) {
        ++call_count;
        Local<Context> receiver_context = *reinterpret_cast<Local<Context>*>(
            info.Data().As<External>()->Value());
        EXPECT_EQ(receiver_context, info.GetIsolate()->GetCurrentContext());
      },
      External::New(isolate(), &receiver_context), signature);
  function_template->InstanceTemplate()->SetAccessorProperty(
      property_key, get_or_set, get_or_set);

  Local<Function> interface =
      function_template->GetFunction(receiver_context).ToLocalChecked();
  Local<Object> object =
      interface->NewInstance(receiver_context).ToLocalChecked();

  EXPECT_EQ(0, call_count);
  object->Get(caller_context, property_key).ToLocalChecked();
  EXPECT_EQ(1, call_count);
  object->Set(caller_context, property_key, Null(isolate())).ToChecked();
  EXPECT_EQ(2, call_count);

  // Test with a compiled version.
  Local<String> object_key = String::NewFromUtf8Literal(isolate(), "object");
  caller_context->Global()->Set(caller_context, object_key, object).ToChecked();
  const char script[] =
      "function f() { object.property; object.property = 0; } "
      "%PrepareFunctionForOptimization(f);"
      "f(); f(); "
      "%OptimizeFunctionOnNextCall(f); "
      "f();";
  Context::Scope scope(caller_context);
  internal::FLAG_allow_natives_syntax = true;
  Script::Compile(caller_context, String::NewFromUtf8Literal(isolate(), script))
      .ToLocalChecked()
      ->Run(caller_context)
      .ToLocalChecked();
  EXPECT_EQ(8, call_count);
}

TEST_F(LapContextTest, CurrentContextInLazyAccessorOnInterface) {
  Local<Context> interface_context = Context::New(isolate());
  Local<Context> caller_context = Context::New(isolate());

  static int call_count;  // The number of calls of the accessor callback.
  call_count = 0;

  Local<FunctionTemplate> function_template = FunctionTemplate::New(isolate());
  Local<String> property_key =
      String::NewFromUtf8Literal(isolate(), "property");
  Local<FunctionTemplate> get_or_set = FunctionTemplate::New(
      isolate(),
      [](const FunctionCallbackInfo<Value>& info) {
        ++call_count;
        Local<Context> interface_context = *reinterpret_cast<Local<Context>*>(
            info.Data().As<External>()->Value());
        EXPECT_EQ(interface_context, info.GetIsolate()->GetCurrentContext());
      },
      External::New(isolate(), &interface_context), Local<Signature>());
  function_template->SetAccessorProperty(property_key, get_or_set, get_or_set);

  Local<Function> interface =
      function_template->GetFunction(interface_context).ToLocalChecked();

  EXPECT_EQ(0, call_count);
  interface->Get(caller_context, property_key).ToLocalChecked();
  EXPECT_EQ(1, call_count);
  interface->Set(caller_context, property_key, Null(isolate())).ToChecked();
  EXPECT_EQ(2, call_count);

  // Test with a compiled version.
  Local<String> interface_key =
      String::NewFromUtf8Literal(isolate(), "Interface");
  caller_context->Global()
      ->Set(caller_context, interface_key, interface)
      .ToChecked();
  const char script[] =
      "function f() { Interface.property; Interface.property = 0; } "
      "%PrepareFunctionForOptimization(f);"
      "f(); f(); "
      "%OptimizeFunctionOnNextCall(f); "
      "f();";
  Context::Scope scope(caller_context);
  internal::FLAG_allow_natives_syntax = true;
  Script::Compile(caller_context, String::NewFromUtf8Literal(isolate(), script))
      .ToLocalChecked()
      ->Run(caller_context)
      .ToLocalChecked();
  EXPECT_EQ(8, call_count);
}

class PropertyNamesTest : public ObjectTest,
                          public testing::WithParamInterface<bool> {
 protected:
  void SetUp() override {
    ObjectTest::SetUp();
    v8::Local<v8::Value> result = RunJS(R"js(
       globalThis.result = {0: 0, 1: 1, a: 2, b: 3};
       globalThis.result[2**32] = '4294967296';
       globalThis.result[2**32-1] = '4294967295';
       globalThis.result[2**32-2] = '4294967294';
       globalThis.result[Symbol('symbol')] = true;
       globalThis.result.__proto__ = {__proto__:null, 2: 4, 3: 5, c: 6, d: 7};
       globalThis.result;)js");
    object_ = result.As<v8::Object>();
    if (GetParam()) {
      // Warm up enum cache
      v8::Local<v8::Value> count = RunJS(R"js(
            let count = 0;
            for (let i in globalThis.result) count++;
            count;
        )js");
      EXPECT_EQ(count.As<v8::Int32>()->Value(), 11);
    }
  }

  void CheckIsSymbolAt(v8::Local<v8::Array> properties, unsigned index,
                       const char* name) {
    v8::Local<v8::Context> context = isolate()->GetCurrentContext();
    v8::Local<v8::Value> value =
        properties->Get(context, v8::Integer::New(isolate(), index))
            .ToLocalChecked();
    EXPECT_TRUE(value->IsSymbol());
    v8::String::Utf8Value symbol_name(
        isolate(), Local<Symbol>::Cast(value)->Description(isolate()));
    if (strcmp(name, *symbol_name) != 0) {
      FATAL("properties[%u] was Symbol('%s') instead of Symbol('%s').", index,
            name, *symbol_name);
    }
  }

  void CheckStringArray(v8::Local<v8::Array> properties, unsigned length,
                        const char* names[]) {
    v8::Local<v8::Context> context = isolate()->GetCurrentContext();
    EXPECT_EQ(length, properties->Length());
    for (unsigned i = 0; i < length; i++) {
      v8::Local<v8::Value> value =
          properties->Get(context, v8::Integer::New(isolate(), i))
              .ToLocalChecked();
      if (names[i] == nullptr) {
        EXPECT_TRUE(value->IsSymbol());
      } else {
        v8::String::Utf8Value elm(isolate(), value);
        if (strcmp(names[i], *elm) != 0) {
          FATAL("properties[%u] was '%s' instead of '%s'.", i, *elm, names[i]);
        }
      }
    }
  }

  v8::Local<Object> object_;
  const v8::PropertyFilter default_filter =
      static_cast<v8::PropertyFilter>(v8::ONLY_ENUMERABLE | v8::SKIP_SYMBOLS);
  const v8::PropertyFilter include_symbols_filter = v8::ONLY_ENUMERABLE;
  const v8::PropertyFilter only_symbols_filter =
      static_cast<v8::PropertyFilter>(v8::ONLY_ENUMERABLE | v8::SKIP_STRINGS);
};

TEST_P(PropertyNamesTest, Test1) {
  v8::Local<v8::Array> properties =
      object_->GetPropertyNames(context()).ToLocalChecked();
  const char* expected_properties[] = {"0", "1",          "4294967294", "a",
                                       "b", "4294967296", "4294967295", "2",
                                       "3", "c",          "d"};
  CheckStringArray(properties, 11, expected_properties);
  properties = object_
                   ->GetPropertyNames(
                       context(), v8::KeyCollectionMode::kIncludePrototypes,
                       default_filter, v8::IndexFilter::kIncludeIndices)
                   .ToLocalChecked();
  CheckStringArray(properties, 11, expected_properties);
}

TEST_P(PropertyNamesTest, Test2) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(
              context(), v8::KeyCollectionMode::kIncludePrototypes,
              include_symbols_filter, v8::IndexFilter::kIncludeIndices)
          .ToLocalChecked();
  const char* expected_properties[] = {"0", "1",          "4294967294", "a",
                                       "b", "4294967296", "4294967295", nullptr,
                                       "2", "3",          "c",          "d"};
  CheckStringArray(properties, 12, expected_properties);
  CheckIsSymbolAt(properties, 7, "symbol");
}

TEST_P(PropertyNamesTest, Test3) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(context(),
                             v8::KeyCollectionMode::kIncludePrototypes,
                             default_filter, v8::IndexFilter::kSkipIndices)
          .ToLocalChecked();
  const char* expected_properties2[] = {"a",          "b", "4294967296",
                                        "4294967295", "c", "d"};
  CheckStringArray(properties, 6, expected_properties2);
}

TEST_P(PropertyNamesTest, Test4) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(
              context(), v8::KeyCollectionMode::kIncludePrototypes,
              include_symbols_filter, v8::IndexFilter::kSkipIndices)
          .ToLocalChecked();
  const char* expected_properties[] = {"a",     "b", "4294967296", "4294967295",
                                       nullptr, "c", "d"};
  CheckStringArray(properties, 7, expected_properties);
  CheckIsSymbolAt(properties, 4, "symbol");
}

TEST_P(PropertyNamesTest, Test5) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(context(), v8::KeyCollectionMode::kOwnOnly,
                             default_filter, v8::IndexFilter::kIncludeIndices)
          .ToLocalChecked();
  const char* expected_properties3[] = {
      "0", "1", "4294967294", "a", "b", "4294967296", "4294967295",
  };
  CheckStringArray(properties, 7, expected_properties3);
}

TEST_P(PropertyNamesTest, Test6) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(context(), v8::KeyCollectionMode::kOwnOnly,
                             include_symbols_filter,
                             v8::IndexFilter::kIncludeIndices)
          .ToLocalChecked();
  const char* expected_properties[] = {
      "0", "1", "4294967294", "a", "b", "4294967296", "4294967295", nullptr};
  CheckStringArray(properties, 8, expected_properties);
  CheckIsSymbolAt(properties, 7, "symbol");
}

TEST_P(PropertyNamesTest, Test7) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(context(), v8::KeyCollectionMode::kOwnOnly,
                             default_filter, v8::IndexFilter::kSkipIndices)
          .ToLocalChecked();
  const char* expected_properties4[] = {"a", "b", "4294967296", "4294967295"};
  CheckStringArray(properties, 4, expected_properties4);
}

TEST_P(PropertyNamesTest, Test) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(context(), v8::KeyCollectionMode::kOwnOnly,
                             include_symbols_filter,
                             v8::IndexFilter::kSkipIndices)
          .ToLocalChecked();
  const char* expected_properties[] = {"a", "b", "4294967296", "4294967295",
                                       nullptr};
  CheckStringArray(properties, 5, expected_properties);
  CheckIsSymbolAt(properties, 4, "symbol");
}

TEST_P(PropertyNamesTest, Test8) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(context(),
                             v8::KeyCollectionMode::kIncludePrototypes,
                             only_symbols_filter, v8::IndexFilter::kSkipIndices)
          .ToLocalChecked();
  const char* expected_properties[] = {nullptr};
  CheckStringArray(properties, 1, expected_properties);
  CheckIsSymbolAt(properties, 0, "symbol");
}

TEST_P(PropertyNamesTest, Test9) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(context(), v8::KeyCollectionMode::kOwnOnly,
                             only_symbols_filter, v8::IndexFilter::kSkipIndices)
          .ToLocalChecked();
  const char* expected_properties[] = {nullptr};
  CheckStringArray(properties, 1, expected_properties);
  CheckIsSymbolAt(properties, 0, "symbol");
}

TEST_P(PropertyNamesTest, Test10) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(
              context(), v8::KeyCollectionMode::kIncludePrototypes,
              only_symbols_filter, v8::IndexFilter::kIncludeIndices)
          .ToLocalChecked();
  const char* expected_properties[] = {nullptr};
  CheckStringArray(properties, 1, expected_properties);
  CheckIsSymbolAt(properties, 0, "symbol");
}

TEST_P(PropertyNamesTest, Test11) {
  v8::Local<v8::Array> properties =
      object_
          ->GetPropertyNames(context(), v8::KeyCollectionMode::kOwnOnly,
                             only_symbols_filter,
                             v8::IndexFilter::kIncludeIndices)
          .ToLocalChecked();
  const char* expected_properties[] = {nullptr};
  CheckStringArray(properties, 1, expected_properties);
  CheckIsSymbolAt(properties, 0, "symbol");
}

INSTANTIATE_TEST_SUITE_P(
    PropertyNamesTestGroup, PropertyNamesTest, testing::Bool(),
    [](const testing::TestParamInfo<PropertyNamesTest::ParamType>& info) {
      return info.param ? "enum_cache" : "no_enum_cache";
    });

}  // namespace
}  // namespace v8
