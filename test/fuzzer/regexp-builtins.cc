// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <random>
#include <string>

#include "include/v8.h"
#include "src/factory.h"
#include "src/objects-inl.h"
#include "src/objects.h"
#include "src/regexp/jsregexp.h"
#include "test/fuzzer/fuzzer-support.h"

// This is a snapshot of mjsunit.js generated using `xxd -i mjsunit.js`.
#include "test/fuzzer/regexp-builtins/mjsunit.js.h"

using namespace v8::internal;

namespace {

#define REGEXP_BUILTINS(V)   \
  V(Exec, exec)              \
  V(Match, Symbol.match)     \
  V(Replace, Symbol.replace) \
  V(Search, Symbol.search)   \
  V(Split, Symbol.split)     \
  V(Test, test)

struct FuzzerArgs {
  std::string input_string;
  std::mt19937 gen;
  v8::Local<v8::Context> context;
  Isolate* isolate;
};

enum RegExpBuiltin {
#define CASE(name, ...) kRegExpPrototype##name,
  REGEXP_BUILTINS(CASE)
#undef CASE
      kRegExpBuiltinCount,
  kFirstRegExpBuiltin = kRegExpPrototypeExec,
  kLastRegExpBuiltin = kRegExpPrototypeTest,
};

STATIC_ASSERT(kFirstRegExpBuiltin == 0);
STATIC_ASSERT(kLastRegExpBuiltin == kRegExpBuiltinCount - 1);

#define CASE(name, ...) void TestRegExpPrototype##name(FuzzerArgs* args);
REGEXP_BUILTINS(CASE)
#undef CASE

v8::Local<v8::String> v8_str(const char* s) {
  return v8::String::NewFromUtf8(v8::Isolate::GetCurrent(), s,
                                 v8::NewStringType::kNormal)
      .ToLocalChecked();
}

v8::MaybeLocal<v8::Value> CompileRun(v8::Local<v8::Context> context,
                                     const char* source) {
  v8::Local<v8::Script> script;
  v8::MaybeLocal<v8::Script> maybe_script =
      v8::Script::Compile(context, v8_str(source));

  if (!maybe_script.ToLocal(&script)) return v8::MaybeLocal<v8::Value>();
  return script->Run(context);
}

template <class T>
T RandomNumber(FuzzerArgs* args, T from, T to) {
  std::uniform_int_distribution<T> dis(from, to);
  return dis(args->gen);
}

void CompileMjsunit(const FuzzerArgs* args) {
  std::string source(reinterpret_cast<const char*>(test_mjsunit_mjsunit_js),
                     test_mjsunit_mjsunit_js_len);
  CompileRun(args->context, source.c_str()).ToLocalChecked();
}

std::string NaiveEscape(std::string input, const char* charset) {
  std::string out;
  for (size_t i = 0; i < input.size(); i++) {
    // Just omit newlines and \0 chars and naively replace other escaped chars.
    const char c = input[i];
    if (c == '\r' || c == '\n' || c == '\0') continue;
    out += (std::strchr(charset, input[i]) != nullptr) ? '_' : c;
  }

  return out;
}

std::string GenerateRandomString(FuzzerArgs* args, size_t length) {
  const char kFillerChar = '\0';
  std::string s(length, kFillerChar);

  for (size_t i = 0; i < length; i++) {
    // TODO: Limited to an ASCII subset for now.
    s[i] = static_cast<char>(RandomNumber(args, 0x20, 0x7F));
  }

  return s;
}

std::string GenerateRandomPattern(FuzzerArgs* args) {
  const size_t kMaxPatternLength = 16;
  return GenerateRandomString(args, RandomNumber(args, 1UL, kMaxPatternLength));
}

std::string PickRandomPresetPattern(FuzzerArgs* args) {
  static const char* preset_patterns[] = {
      ".",         // Always matches.
      "\\P{Any}",  // Never matches.
      "^",         // Zero-width assertion, matches once.
      "",          // Zero-width assertion, matches once.
      "(?=.)",     // Zero-width assertion, matches at every position.
      "\\b",       // Zero-width assertion, matches at each word boundary.
      "()",      // Zero-width assertion, matches at every position with groups.
      "(?<a>)",  // Likewise but with named groups.
      "((((.).).).)",
      "(?<a>(?<b>(?<c>(?<d>.).).).)",
  };
  static const int preset_pattern_count = arraysize(preset_patterns);

  return std::string(
      preset_patterns[RandomNumber(args, 0, preset_pattern_count - 1)]);
}

std::string PickPattern(FuzzerArgs* args) {
  enum {
    kGenerateRandomPattern,
    kPickRandomPresetPattern,
    kUseInputString,
    kFirst = kGenerateRandomPattern,
    kLast = kUseInputString,
  };

  switch (RandomNumber(args, kFirst, kLast)) {
    case kGenerateRandomPattern:
      return NaiveEscape(GenerateRandomPattern(args), "/");
    case kPickRandomPresetPattern:
      return PickRandomPresetPattern(args);
    case kUseInputString:
      return NaiveEscape(args->input_string, "/");
  }

  UNREACHABLE();
}

std::string GenerateRandomString(FuzzerArgs* args) {
  const size_t kMaxStringLength = 256;
  return GenerateRandomString(args, RandomNumber(args, 1UL, kMaxStringLength));
}

std::string PickSubjectString(FuzzerArgs* args) {
  enum {
    kGenerateRandomSubjectString,
    kUseInputString,
    kFirst = kGenerateRandomSubjectString,
    kLast = kUseInputString,
  };

  switch (RandomNumber(args, kFirst, kLast)) {
    case kGenerateRandomSubjectString:
      return NaiveEscape(GenerateRandomString(args), "\'");
    case kUseInputString:
      return NaiveEscape(args->input_string, "\'");
  }

  UNREACHABLE();
}

std::string GenerateRandomFlags(FuzzerArgs* args) {
  constexpr size_t kFlagCount = JSRegExp::FlagCount();
  CHECK_EQ(JSRegExp::kDotAll, 1 << (kFlagCount - 1));

  const size_t flags = RandomNumber(args, 0UL, (1UL << kFlagCount) - 1);

  int cursor = 0;
  char buffer[kFlagCount] = {'\0'};

  if (flags & JSRegExp::kGlobal) buffer[cursor++] = 'g';
  if (flags & JSRegExp::kIgnoreCase) buffer[cursor++] = 'i';
  if (flags & JSRegExp::kMultiline) buffer[cursor++] = 'm';
  if (flags & JSRegExp::kSticky) buffer[cursor++] = 'y';
  if (flags & JSRegExp::kUnicode) buffer[cursor++] = 'u';
  if (flags & JSRegExp::kDotAll) buffer[cursor++] = 's';

  return std::string(buffer, cursor);
}

void RunSanityCheck(FuzzerArgs* args) {
  CompileRun(args->context, "assertEquals(42, 42);").ToLocalChecked();
}

void RunTest(FuzzerArgs* args) {
  TestRegExpPrototypeExec(args);  // TODO: Remove me.

  switch (RandomNumber(args, kFirstRegExpBuiltin, kLastRegExpBuiltin)) {
#define CASE(name, ...)              \
  case kRegExpPrototype##name:       \
    TestRegExpPrototype##name(args); \
    break;
    REGEXP_BUILTINS(CASE)
#undef CASE
    default:
      UNREACHABLE();
  }
}

void TestRegExpPrototypeExec(FuzzerArgs* args) {
  std::string test_string = "re.exec(str)";
  std::string pattern_string = PickPattern(args);
  std::string flags_string = GenerateRandomFlags(args);
  std::string subject_string = PickSubjectString(args);

  // clang-format off
  std::stringstream ss;
  ss << "function test() {\n"
     << "  const re = /"  << pattern_string << "/"
                          << flags_string << ";\n"
     << "  const str = '" << subject_string << "';\n"
     << "  const result = re.exec(str);\n"
     << "  return { result: result, re: re };\n"
     << "}\n"
     << "%SetForceSlowPath(false);\n"
     << "test();  // Run once ahead of time to compile the regexp.\n"
     << "const fast = test();\n"
     << "%SetForceSlowPath(true);\n"
     << "const slow = test();\n"
     << "%SetForceSlowPath(false);\n"
     << "assertEquals(fast.result, slow.result);\n"
     << "assertEquals(fast.result.groups, slow.result.groups);\n"
     << "assertEquals(fast.re.lastIndex, slow.re.lastIndex);\n";
  std::string buffer = ss.str();
  // clang-format on

  // TODO: Better pattern/subject. We can just hand-craft several cases we care
  // about (match/no match/multiple matches, zero-width match, groups, named
  // groups, dotAll with dot). Subject should be flat/cons/split, one/two-byte.
  // A final variant is using the random string as source.
  // TODO: lastIndex selection.
  // TODO: Implement other builtins.

  v8::Local<v8::Value> result;
  if (!CompileRun(args->context, buffer.c_str()).ToLocal(&result)) {
    printf("Exception thrown when running:\n```\n%s\n```\n", buffer.c_str());
    args->isolate->clear_pending_exception();
  } else {
    printf("Ran successfully:\n```\n%s\n```\n", buffer.c_str());
  }
}

void TestRegExpPrototypeMatch(FuzzerArgs* args) {
  // TODO.
  printf("Match\n");
}

void TestRegExpPrototypeReplace(FuzzerArgs* args) {
  // TODO.
  printf("Replace\n");
}

void TestRegExpPrototypeSearch(FuzzerArgs* args) {
  // TODO.
  printf("Search\n");
}

void TestRegExpPrototypeSplit(FuzzerArgs* args) {
  // TODO.
  printf("Split\n");
}

void TestRegExpPrototypeTest(FuzzerArgs* args) {
  // TODO.
  printf("Test\n");
}

#undef REGEXP_BUILTINS

}  // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  // Flag definitions.

  FLAG_allow_natives_syntax = true;

  // V8 setup.

  v8_fuzzer::FuzzerSupport* support = v8_fuzzer::FuzzerSupport::Get();
  v8::Isolate* isolate = support->GetIsolate();
  Isolate* i_isolate = reinterpret_cast<i::Isolate*>(isolate);
  v8::Isolate::Scope isolate_scope(isolate);
  v8::HandleScope handle_scope(isolate);
  v8::Local<v8::Context> context = support->GetContext();
  v8::Context::Scope context_scope(context);
  v8::TryCatch try_catch(isolate);

  CHECK(!i_isolate->has_pending_exception());

  // Hash the input data to get our random seed.

  std::string data_as_string(reinterpret_cast<const char*>(data), size);
  const size_t data_hash = std::hash<std::string>{}(data_as_string);

  // Set up args.

  FuzzerArgs args;
  args.input_string = data_as_string;
  args.gen = std::mt19937(data_hash);
  args.context = context;
  args.isolate = i_isolate;

  // Compile the mjsunit snapshot for assertEquals and other helper functions.

  CompileMjsunit(&args);
  RunSanityCheck(&args);

  // And run.

  RunTest(&args);

  CHECK(!i_isolate->has_pending_exception());
  return 0;
}
