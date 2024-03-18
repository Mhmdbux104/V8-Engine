// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <json/json.h>
// #include <stringio>

#include "include/v8-json.h"
#include "test/unittests/fuzztest.h"
#include "test/unittests/regexp/regex_grammar.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace {

class RegExpTest : public fuzztest::PerFuzzTestFixtureAdapter<TestWithContext> {
 public:
  RegExpTest() : context_(context()), isolate_(isolate()) {
    internal::v8_flags.expose_gc = true;
    Isolate::Scope isolate_scope(isolate_);
    v8::HandleScope handle_scope(isolate_);
    v8::Context::Scope context_scope(context_);
    v8::TryCatch try_catch(isolate_);
  }
  ~RegExpTest() override = default;

  void ParseValidRegexpP(const std::string&);

 private:
  Local<Context> context_;
  Isolate* isolate_;
};

void RegExpTest::ParseValidRegexpP(const std::string& input) {
  v8::Local<v8::String> source;

  if (!v8::String::NewFromUtf8(isolate_, input.c_str(),
                               v8::NewStringType::kNormal, input.size())
           .ToLocal(&source)) {
    return;
  }
  if (input.size() > 50) {
    std::cout << "Input: " << input << " end" << std::endl;
    ASSERT_TRUE(false);
  }
  // v8::JSON::Parse(context_, source).IsEmpty();
  isolate_->RequestGarbageCollectionForTesting(
      v8::Isolate::kFullGarbageCollection);
}

V8_FUZZ_TEST_F(RegExpTest, ParseValidRegexpP)
    .WithDomains(fuzztest::internal_no_adl::InExpGrammar());

}  // namespace
}  // namespace v8
