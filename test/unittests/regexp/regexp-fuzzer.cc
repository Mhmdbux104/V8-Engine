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

  bool CreateRegExp(const std::string&, const i::JSRegExp::Flags&,
                    i::Handle<i::JSRegExp>&);
  void RunRegExpOneByteP(const std::string&, const i::JSRegExp::Flags&,
                         const std::vector<uint8_t>& test_string);
  void Test(i::Handle<i::JSRegExp>, i::Handle<i::String>,
            i::Handle<i::RegExpMatchInfo>);

 private:
  Local<Context> context_;
  Isolate* isolate_;
  i::Isolate* i_isolate_;
  i::Factory* factory_;
};

static fuzztest::Domain<i::JSRegExp::Flags> ArbitraryFlags() {
  auto flag_element = fuzztest::ElementOf<i::JSRegExp::Flags>(
      {i::JSRegExp::kHasIndices, i::JSRegExp::kGlobal, i::JSRegExp::kIgnoreCase,
       i::JSRegExp::kMultiline, i::JSRegExp::kSticky, i::JSRegExp::kUnicode,
       i::JSRegExp::kUnicodeSets, i::JSRegExp::kDotAll});
  auto elements = fuzztest::VectorOf(flag_element).WithMaxSize(7);
  return fuzztest::Map(
      [](const std::vector<i::JSRegExp::Flags>& flags) {
        i::JSRegExp::Flags result;
        for (auto flag : flags) {
          result |= flag;
        }
        return result;
      },
      elements);
}

static fuzztest::Domain<i::JSRegExp::Flags> ArbitraryFlags2() {
  auto bits = fuzztest::BitFlagCombinationOf(
      {i::JSRegExp::kHasIndices, i::JSRegExp::kGlobal, i::JSRegExp::kIgnoreCase,
       i::JSRegExp::kMultiline, i::JSRegExp::kSticky, i::JSRegExp::kUnicode,
       i::JSRegExp::kUnicodeSets, i::JSRegExp::kDotAll});

  return fuzztest::Map(
      [](auto bits) { return static_cast<i::JSRegExp::Flags>(bits); }, bits);
}

void RegExpTest::Test(i::Handle<i::JSRegExp> regexp,
                      i::Handle<i::String> subject) {
  v8::TryCatch try_catch(isolate_);
  // Exceptions will be swallowed by the try/catch above.
  USE(i::RegExp::Exec(i_isolate_, regexp, subject, 0, i::RegExpMatchInfo::New(i_isolate_, 2)));
}

bool RegExpTest::CreateRegExp(const std::string& input,
                              const i::JSRegExp::Flags& flag,
                              i::Handle<i::JSRegExp>& regexp) {
  CHECK(!i_isolate_->has_exception());
  if (input.size() > INT_MAX) return false;

  i::MaybeHandle<i::String> maybe_source =
      factory_->NewStringFromUtf8(v8::base::CStrVector(input.c_str()));
  i::Handle<i::String> source;
  if (!maybe_source.ToHandle(&source)) {
    i_isolate_->clear_exception();
    return false;
  }

  {
    CHECK(!i_isolate_->has_exception());
    v8::TryCatch try_catch_inner(isolate_);
    i::MaybeHandle<i::JSRegExp> maybe_regexp =
        i::JSRegExp::New(i_isolate_, source, flag);
    if (!maybe_regexp.ToHandle(&regexp)) {
      i_isolate_->clear_exception();
      return false;
    }
  }
  return true;
}

void RegExpTest::RunRegExpOneByteP(const std::string& regexp_input,
                                   const i::JSRegExp::Flags& flag,
                                   const std::vector<uint8_t>& test_input) {
  i::Handle<i::JSRegExp> regexp;
  if (!CreateRegExp(regexp_input, flag, regexp)) return;

  auto results_array = ;

  auto v8_test_input =
      v8::base::Vector<const uint8_t>(test_input.data(), test_input.size());

  auto v8_string =
      factory_->NewStringFromOneByte(v8_test_input).ToHandleChecked();

  Test(regexp, v8_string, results_array);

  isolate_->RequestGarbageCollectionForTesting(
      v8::Isolate::kFullGarbageCollection);
}

V8_FUZZ_TEST_F(RegExpTest, RunRegExpOneByteP)
    .WithDomains(fuzztest::internal_no_adl::InExpGrammar(), ArbitraryFlags2(),
                 fuzztest::ContainerOf<std::vector<uint8_t>>(
                     fuzztest::Arbitrary<uint8_t>()));

}  // namespace
}  // namespace v8
