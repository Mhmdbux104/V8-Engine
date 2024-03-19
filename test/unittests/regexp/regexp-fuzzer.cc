// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/regexp.h"
#include "test/unittests/fuzztest.h"
#include "test/unittests/regexp/regexp-grammar.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace {

class RegExpTest : public fuzztest::PerFuzzTestFixtureAdapter<TestWithContext> {
 public:
  RegExpTest()
      : context_(context()),
        isolate_(isolate()),
        i_isolate_(reinterpret_cast<i::Isolate*>(isolate_)),
        factory_(i_isolate_->factory()) {
    internal::v8_flags.expose_gc = true;
    Isolate::Scope isolate_scope(isolate_);
    v8::HandleScope handle_scope(isolate_);
    v8::Context::Scope context_scope(context_);
    v8::TryCatch try_catch(isolate_);
  }
  ~RegExpTest() override = default;

  void ParseValidRegexpP(const std::string&, i::JSRegExp::Flags);

 private:
  Local<Context> context_;
  Isolate* isolate_;
  i::Isolate* i_isolate_;
  i::Factory* factory_;
};

static fuzztest::Domain<i::JSRegExp::Flags> ArbitraryFlags() {
  auto flag_element = fuzztest::ElementOf<i::JSRegExp::Flags>(
          {i::JSRegExp::kHasIndices, i::JSRegExp::kGlobal, i::JSRegExp::kIgnoreCase,
           i::JSRegExp::kMultiline, i::JSRegExp::kSticky, i::JSRegExp::kUnicode, i::JSRegExp::kUnicodeSets,
           i::JSRegExp::kDotAll});
  auto elements = fuzztest::VectorOf(flag_element).WithMaxSize(7);
  return fuzztest::Map(
      [](const std::vector<i::JSRegExp::Flags>& flags) {
        i::JSRegExp::Flags result;
        for (auto flag : flags) {
          result |= flag;
        }
        return result;
      }, elements);
}

static fuzztest::Domain<i::JSRegExp::Flags> ArbitraryFlags2() {
  auto bits = fuzztest::BitFlagCombinationOf({i::JSRegExp::kHasIndices, i::JSRegExp::kGlobal, i::JSRegExp::kIgnoreCase,
           i::JSRegExp::kMultiline, i::JSRegExp::kSticky, i::JSRegExp::kUnicode, i::JSRegExp::kUnicodeSets,
           i::JSRegExp::kDotAll});

  return fuzztest::Map(
      [](auto bits) {
        return static_cast<i::JSRegExp::Flags>(bits);
      }, bits);
}
void RegExpTest::ParseValidRegexpP(const std::string& input,
                                   i::JSRegExp::Flags flag) {
  // v8::Local<v8::String> source;
  // i::Handle<i::String> source;
  CHECK(!i_isolate_->has_exception());
  if (input.size() > INT_MAX) return;

  i::MaybeHandle<i::String> maybe_source =
      factory_->NewStringFromUtf8(v8::base::CStrVector(input.c_str()));
  i::Handle<i::String> source;
  if (!maybe_source.ToHandle(&source)) {
    i_isolate_->clear_exception();
    return;
  }

  i::Handle<i::JSRegExp> regexp;
  {
    CHECK(!i_isolate_->has_exception());
    v8::TryCatch try_catch_inner(isolate_);
    i::MaybeHandle<i::JSRegExp> maybe_regexp =
        i::JSRegExp::New(i_isolate_, source, i::JSRegExp::kGlobal);
    if (!maybe_regexp.ToHandle(&regexp)) {
      i_isolate_->clear_exception();
      // ASSERT_TRUE(false);
      return;
    }
  }
  if (input.size() > 10) {
    std::cout << "Input: " << input << " " << flag << " end" << std::endl;
    ASSERT_TRUE(false);
  }
  // v8::JSON::Parse(context_, source).IsEmpty();
  isolate_->RequestGarbageCollectionForTesting(
      v8::Isolate::kFullGarbageCollection);
}

V8_FUZZ_TEST_F(RegExpTest, ParseValidRegexpP)
    .WithDomains(fuzztest::internal_no_adl::InExpGrammar(), ArbitraryFlags2());

}  // namespace
}  // namespace v8
