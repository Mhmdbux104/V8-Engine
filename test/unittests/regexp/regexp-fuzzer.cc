// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/regexp.h"
#include "test/unittests/fuzztest.h"
#include "test/unittests/regexp/regexp-grammar.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace {

template <class T>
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

  void RunRegExp(const std::string&, const i::JSRegExp::Flags&,
                 const std::vector<T>&);

 protected:
  virtual i::Handle<i::String> CreateString(v8::base::Vector<const T>) = 0;
  bool CreateRegExp(const std::string&, const i::JSRegExp::Flags&,
                    i::Handle<i::JSRegExp>&);
  void Test(i::Handle<i::JSRegExp>, i::Handle<i::String>);

  Local<Context> context_;
  Isolate* isolate_;
  i::Isolate* i_isolate_;
  i::Factory* factory_;
};

static fuzztest::Domain<i::JSRegExp::Flags> ArbitraryFlags() {
  auto bits = fuzztest::BitFlagCombinationOf(
      {i::JSRegExp::kHasIndices, i::JSRegExp::kGlobal, i::JSRegExp::kIgnoreCase,
       i::JSRegExp::kMultiline, i::JSRegExp::kSticky, i::JSRegExp::kUnicode,
       i::JSRegExp::kUnicodeSets, i::JSRegExp::kDotAll});

  return fuzztest::Map(
      [](auto bits) { return static_cast<i::JSRegExp::Flags>(bits); }, bits);
}

template <typename T>
static fuzztest::Domain<std::vector<T>> ArbitraryBytes(
    const std::vector<T>& example) {
  auto signed_to_unsigned = [](const char& cr) { return static_cast<T>(cr); };

  auto just_example = fuzztest::Just(example);

  auto simple_char =
      fuzztest::OneOf(fuzztest::InRange('a', 'b'), fuzztest::Just(' '));
  auto unsigned_simple_char = fuzztest::Map(signed_to_unsigned, simple_char);
  auto simple_chars =
      fuzztest::ContainerOf<std::vector<T>>(unsigned_simple_char)
          .WithMaxSize(10);

  auto unsigned_ascii =
      fuzztest::Map(signed_to_unsigned, fuzztest::PrintableAsciiChar());
  auto printable_chars =
      fuzztest::ContainerOf<std::vector<T>>(unsigned_ascii).WithMaxSize(10);

  auto arbitrary_chars =
      fuzztest::ContainerOf<std::vector<T>>(fuzztest::Arbitrary<T>())
          .WithMaxSize(10);

  return fuzztest::OneOf(just_example, simple_chars, printable_chars,
                         arbitrary_chars);
}

static fuzztest::Domain<std::vector<uint8_t>> ArbitraryOneBytes() {
  std::vector<uint8_t> foobar{'f', 'o', 'o', 'b', 'a', 'r'};
  return ArbitraryBytes<uint8_t>(foobar);
}

static fuzztest::Domain<std::vector<v8::base::uc16>> ArbitraryTwoBytes() {
  std::vector<v8::base::uc16> foobar{'f', 0xD83D, 0xDCA9, 'b', 'a', 0x2603};
  return ArbitraryBytes<v8::base::uc16>(foobar);
}

template <class T>
void RegExpTest<T>::Test(i::Handle<i::JSRegExp> regexp,
                         i::Handle<i::String> subject) {
  v8::TryCatch try_catch(isolate_);
  // Exceptions will be swallowed by the try/catch above.
  USE(i::RegExp::Exec(i_isolate_, regexp, subject, 0,
                      i::RegExpMatchInfo::New(i_isolate_, 2)));
}

template <class T>
bool RegExpTest<T>::CreateRegExp(const std::string& input,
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

template <class T>
void RegExpTest<T>::RunRegExp(const std::string& regexp_input,
                              const i::JSRegExp::Flags& flag,
                              const std::vector<T>& test_input) {
  i::Handle<i::JSRegExp> regexp;
  if (!CreateRegExp(regexp_input, flag, regexp)) return;

  auto subject =
      v8::base::Vector<const T>(test_input.data(), test_input.size());

  Test(regexp, CreateString(subject));
  Test(regexp, factory_->empty_string());

  isolate_->RequestGarbageCollectionForTesting(
      v8::Isolate::kFullGarbageCollection);
}

class RegExpOneByteTest : public RegExpTest<uint8_t> {
 protected:
  i::Handle<i::String> CreateString(
      v8::base::Vector<const uint8_t> test_input) {
    return factory_->NewStringFromOneByte(test_input).ToHandleChecked();
  }
};

V8_FUZZ_TEST_F(RegExpOneByteTest, RunRegExp)
    .WithDomains(fuzztest::internal_no_adl::InExpGrammar(), ArbitraryFlags(),
                 ArbitraryOneBytes());

class RegExpTwoByteTest : public RegExpTest<v8::base::uc16> {
 protected:
  i::Handle<i::String> CreateString(
      v8::base::Vector<const v8::base::uc16> test_input) {
    return factory_->NewStringFromTwoByte(test_input).ToHandleChecked();
  }
};

V8_FUZZ_TEST_F(RegExpTwoByteTest, RunRegExp)
    .WithDomains(fuzztest::internal_no_adl::InExpGrammar(), ArbitraryFlags(),
                 ArbitraryTwoBytes());

}  // namespace
}  // namespace v8
