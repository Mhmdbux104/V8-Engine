// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <limits.h>
#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>

#include "include/v8.h"
#include "src/factory.h"
#include "src/objects-inl.h"
#include "src/objects.h"
#include "src/regexp/jsregexp.h"
#include "test/fuzzer/fuzzer-support.h"

// This is a snapshot of mjsunit.js generated using `xxd -i mjsunit.js`.
#include "test/fuzzer/regexp-builtins/mjsunit.js.h"

namespace v8 {
namespace internal {
namespace {

#define REGEXP_BUILTINS(V)   \
  V(Exec, exec)              \
  V(Match, Symbol.match)     \
  V(Replace, Symbol.replace) \
  V(Search, Symbol.search)   \
  V(Split, Symbol.split)     \
  V(Test, test)

struct FuzzerArgs {
  int input_cursor;
  std::string input_string;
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

uint8_t RandomByte(FuzzerArgs* args) {
  int index = args->input_cursor++;
  return static_cast<uint8_t>(args->input_string[index]);
}

void CompileMjsunit(const FuzzerArgs* args) {
  std::string source(reinterpret_cast<const char*>(test_mjsunit_mjsunit_js),
                     test_mjsunit_mjsunit_js_len);
  CompileRun(args->context, source.c_str()).ToLocalChecked();
}

std::string NaiveEscape(const std::string& input, const char* charset) {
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
  // TODO(jgruber): Limited to an ASCII subset for now.
  std::string s(length, '\0');
  for (size_t i = 0; i < length; i++) {
    s[i] = static_cast<char>((RandomByte(args) % 0x5F) + 0x20);
  }

  return s;
}

std::string GenerateRandomPattern(FuzzerArgs* args) {
  const int kMaxPatternLength = 16;
  return GenerateRandomString(args, (RandomByte(args) % kMaxPatternLength) + 1);
}

std::string PickRandomPresetPattern(FuzzerArgs* args) {
  static const char* preset_patterns[] = {
      ".",         // Always matches.
      "\\P{Any}",  // Never matches.
      "^",         // Zero-width assertion, matches once.
      "(?=.)",     // Zero-width assertion, matches at every position.
      "\\b",       // Zero-width assertion, matches at each word boundary.
      "()",      // Zero-width assertion, matches at every position with groups.
      "(?<a>)",  // Likewise but with named groups.
      "((((.).).).)",
      "(?<a>(?<b>(?<c>(?<d>.).).).)",
  };
  static const int preset_pattern_count = arraysize(preset_patterns);

  return std::string(preset_patterns[RandomByte(args) % preset_pattern_count]);
}

std::string PickPattern(FuzzerArgs* args) {
  if ((RandomByte(args) & 1) == 0) {
    return NaiveEscape(GenerateRandomPattern(args), "/");
  } else {
    return PickRandomPresetPattern(args);
  }
}

std::string GenerateRandomString(FuzzerArgs* args) {
  const int kMaxStringLength = 64;
  return GenerateRandomString(args, RandomByte(args) % kMaxStringLength);
}

std::string PickSubjectString(FuzzerArgs* args) {
  return NaiveEscape(GenerateRandomString(args), "\'");
}

std::string PickReplacementForReplace(FuzzerArgs* args) {
  static const char* candidates[] = {
      "'X'",
      "'$1$2$3'",
      "'$$$&$`$\\'$1'",
      "() => 'X'",
      "(arg0, arg1, arg2, arg3, arg4) => arg0 + arg1 + arg2 + arg3 + arg4",
      "() => 42",
  };
  static const int candidate_count = arraysize(candidates);

  if ((RandomByte(args) & 1) == 0) {
    return candidates[RandomByte(args) % candidate_count];
  } else {
    return std::string("'") + NaiveEscape(GenerateRandomString(args), "'") +
           std::string("'");
  }
}

std::string PickLimitForSplit(FuzzerArgs* args) {
  const int roll = RandomByte(args) & 0x3;

  if (roll == 0) {
    return "undefined";
  } else if (roll == 1) {
    return "'not a number'";
  } else if (roll == 2) {
    return std::to_string(Smi::kMaxValue + RandomByte(args));
  } else {
    return std::to_string(RandomByte(args));
  }
}

std::string GenerateRandomFlags(FuzzerArgs* args) {
  constexpr size_t kFlagCount = JSRegExp::FlagCount();
  CHECK_EQ(JSRegExp::kDotAll, 1 << (kFlagCount - 1));

  const size_t flags = RandomByte(args) & ((1 << kFlagCount) - 1);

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

void RunTest(FuzzerArgs* args) {
  switch (RandomByte(args) % kRegExpBuiltinCount) {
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

std::string GenerateSourceString(const std::string& pattern,
                                 const std::string& flags,
                                 const std::string& subject,
                                 const std::string& test) {
  // clang-format off
  std::stringstream ss;
  ss << "function test() {\n"
     << "  const re = /"  << pattern<< "/"
                          << flags << ";\n"
     << "  const str = '" << subject << "';\n"
     << "  const result = " << test << "\n"
     << "  return { result: result, re: re };\n"
     << "}\n"
     << "%SetForceSlowPath(false);\n"
     << "test();  // Run once ahead of time to compile the regexp.\n"
     << "const fast = test();\n"
     << "%SetForceSlowPath(true);\n"
     << "const slow = test();\n"
     << "%SetForceSlowPath(false);\n";
  // clang-format on
  return ss.str();
}

bool ResultsAreIdentical(FuzzerArgs* args) {
  std::string source =
      "assertEquals(fast.result, slow.result);\n"
      "if (fast.result !== null)\n"
      "  assertEquals(fast.result.groups, slow.result.groups);\n"
      "assertEquals(fast.re.lastIndex, slow.re.lastIndex);\n";

  v8::Local<v8::Value> result;
  v8::TryCatch try_catch(reinterpret_cast<v8::Isolate*>(args->isolate));
  if (!CompileRun(args->context, source.c_str()).ToLocal(&result)) {
    CHECK(try_catch.HasCaught());

    static const int kBufferLength = 256;
    char buffer[kBufferLength + 1];
    try_catch.Message()->Get()->WriteOneByte(
        reinterpret_cast<uint8_t*>(&buffer[0]), 0, kBufferLength);
    fprintf(stderr, "%s\n", buffer);

    args->isolate->clear_pending_exception();
    return false;
  }

  return true;
}

void RunTest(FuzzerArgs* args, const std::string& source) {
  v8::Local<v8::Value> result;
  v8::TryCatch try_catch(reinterpret_cast<v8::Isolate*>(args->isolate));
  if (!CompileRun(args->context, source.c_str()).ToLocal(&result)) {
    args->isolate->clear_pending_exception();
    // No need to verify result if an exception was thrown here, since that
    // implies a syntax error somewhere in the pattern or string. We simply
    // ignore those.

    printf("FAIL\n");
    return;
  }

  CHECK(ResultsAreIdentical(args));
}

void TestRegExpPrototypeExec(FuzzerArgs* args) {
  std::string pattern = PickPattern(args);
  std::string flags = GenerateRandomFlags(args);
  std::string subject = PickSubjectString(args);
  std::string test = "re.exec(str);";
  std::string source = GenerateSourceString(pattern, flags, subject, test);
  RunTest(args, source);
}

void TestRegExpPrototypeMatch(FuzzerArgs* args) {
  std::string pattern = PickPattern(args);
  std::string flags = GenerateRandomFlags(args);
  std::string subject = PickSubjectString(args);
  std::string test = "re[Symbol.match](str);";
  std::string source = GenerateSourceString(pattern, flags, subject, test);
  RunTest(args, source);
}

void TestRegExpPrototypeReplace(FuzzerArgs* args) {
  std::string pattern = PickPattern(args);
  std::string flags = GenerateRandomFlags(args);
  std::string subject = PickSubjectString(args);
  std::string replacement = PickReplacementForReplace(args);
  std::string test = "re[Symbol.replace](str, " + replacement + ");";
  std::string source = GenerateSourceString(pattern, flags, subject, test);
  RunTest(args, source);
}

void TestRegExpPrototypeSearch(FuzzerArgs* args) {
  std::string pattern = PickPattern(args);
  std::string flags = GenerateRandomFlags(args);
  std::string subject = PickSubjectString(args);
  std::string test = "re[Symbol.search](str);";
  std::string source = GenerateSourceString(pattern, flags, subject, test);
  RunTest(args, source);
}

void TestRegExpPrototypeSplit(FuzzerArgs* args) {
  std::string pattern = PickPattern(args);
  std::string flags = GenerateRandomFlags(args);
  std::string subject = PickSubjectString(args);
  std::string limit = PickLimitForSplit(args);
  std::string test = "re[Symbol.split](str, " + limit + ");";
  std::string source = GenerateSourceString(pattern, flags, subject, test);
  RunTest(args, source);
}

void TestRegExpPrototypeTest(FuzzerArgs* args) {
  std::string pattern = PickPattern(args);
  std::string flags = GenerateRandomFlags(args);
  std::string subject = PickSubjectString(args);
  std::string test = "re.test(str);";
  std::string source = GenerateSourceString(pattern, flags, subject, test);
  RunTest(args, source);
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

  std::string data_as_string(reinterpret_cast<const char*>(data), size);

  // Set up args.

  FuzzerArgs args;
  args.input_cursor = 0;
  args.input_string = data_as_string;
  args.context = context;
  args.isolate = i_isolate;

  // And run.

  CompileMjsunit(&args);
  RunTest(&args);

  CHECK(!i_isolate->has_pending_exception());
  return 0;
}

}  // namespace internal
}  // namespace v8
