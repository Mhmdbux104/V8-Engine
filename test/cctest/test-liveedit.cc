// Copyright 2007-2008 the V8 project authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#include <stdlib.h>

#include "src/v8.h"

#include "src/api.h"
#include "src/compiler.h"
#include "src/debug/liveedit.h"
#include "src/objects-inl.h"
#include "src/parsing/parse-info.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {

// Anonymous namespace.
namespace {

class StringCompareInput : public Comparator::Input {
 public:
  StringCompareInput(const char* s1, const char* s2) : s1_(s1), s2_(s2) {
  }
  int GetLength1() {
    return StrLength(s1_);
  }
  int GetLength2() {
    return StrLength(s2_);
  }
  bool Equals(int index1, int index2) {
    return s1_[index1] == s2_[index2];
  }

 private:
  const char* s1_;
  const char* s2_;
};


class DiffChunkStruct : public ZoneObject {
 public:
  DiffChunkStruct(int pos1_param, int pos2_param, int len1_param,
                  int len2_param)
      : pos1(pos1_param),
        pos2(pos2_param),
        len1(len1_param),
        len2(len2_param),
        next(nullptr) {}
  int pos1;
  int pos2;
  int len1;
  int len2;
  DiffChunkStruct* next;
};


class ListDiffOutputWriter : public Comparator::Output {
 public:
  explicit ListDiffOutputWriter(DiffChunkStruct** next_chunk_pointer,
                                Zone* zone)
      : next_chunk_pointer_(next_chunk_pointer), zone_(zone) {
    (*next_chunk_pointer_) = nullptr;
  }
  void AddChunk(int pos1, int pos2, int len1, int len2) {
    current_chunk_ = new(zone_) DiffChunkStruct(pos1, pos2, len1, len2);
    (*next_chunk_pointer_) = current_chunk_;
    next_chunk_pointer_ = &current_chunk_->next;
  }
 private:
  DiffChunkStruct** next_chunk_pointer_;
  DiffChunkStruct* current_chunk_;
  Zone* zone_;
};


void CompareStringsOneWay(const char* s1, const char* s2,
                          int expected_diff_parameter = -1) {
  StringCompareInput input(s1, s2);

  v8::internal::AccountingAllocator allocator;
  Zone zone(&allocator, ZONE_NAME);

  DiffChunkStruct* first_chunk;
  ListDiffOutputWriter writer(&first_chunk, &zone);

  Comparator::CalculateDifference(&input, &writer);

  int len1 = StrLength(s1);
  int len2 = StrLength(s2);

  int pos1 = 0;
  int pos2 = 0;

  int diff_parameter = 0;

  for (DiffChunkStruct* chunk = first_chunk; chunk != nullptr;
       chunk = chunk->next) {
    int diff_pos1 = chunk->pos1;
    int similar_part_length = diff_pos1 - pos1;
    int diff_pos2 = pos2 + similar_part_length;

    CHECK_EQ(diff_pos2, chunk->pos2);

    for (int j = 0; j < similar_part_length; j++) {
      CHECK(pos1 + j < len1);
      CHECK(pos2 + j < len2);
      CHECK_EQ(s1[pos1 + j], s2[pos2 + j]);
    }
    diff_parameter += chunk->len1 + chunk->len2;
    pos1 = diff_pos1 + chunk->len1;
    pos2 = diff_pos2 + chunk->len2;
  }
  {
    // After last chunk.
    int similar_part_length = len1 - pos1;
    CHECK_EQ(similar_part_length, len2 - pos2);
    USE(len2);
    for (int j = 0; j < similar_part_length; j++) {
      CHECK(pos1 + j < len1);
      CHECK(pos2 + j < len2);
      CHECK_EQ(s1[pos1 + j], s2[pos2 + j]);
    }
  }

  if (expected_diff_parameter != -1) {
    CHECK_EQ(expected_diff_parameter, diff_parameter);
  }
}

void CompareStrings(const char* s1, const char* s2,
                    int expected_diff_parameter = -1) {
  CompareStringsOneWay(s1, s2, expected_diff_parameter);
  CompareStringsOneWay(s2, s1, expected_diff_parameter);
}
}  // Anonymous namespace.

// --- T h e   A c t u a l   T e s t s

TEST(LiveEditDiffer) {
  CompareStrings("zz1zzz12zz123zzz", "zzzzzzzzzz", 6);
  CompareStrings("zz1zzz12zz123zzz", "zz0zzz0zz0zzz", 9);
  CompareStrings("123456789", "987654321", 16);
  CompareStrings("zzz", "yyy", 6);
  CompareStrings("zzz", "zzz12", 2);
  CompareStrings("zzz", "21zzz", 2);
  CompareStrings("cat", "cut", 2);
  CompareStrings("ct", "cut", 1);
  CompareStrings("cat", "ct", 1);
  CompareStrings("cat", "cat", 0);
  CompareStrings("", "", 0);
  CompareStrings("cat", "", 3);
  CompareStrings("a cat", "a capybara", 7);
  CompareStrings("abbabababababaaabbabababababbabbbbbbbababa",
                 "bbbbabababbbabababbbabababababbabbababa");
}

TEST(LiveEditCompareScripts) {
  LocalContext env;
  v8::HandleScope scope(env->GetIsolate());
  if (env->GetIsolate()) return;
  // temporary disable.
  v8::Local<v8::Context> context = env.local();
  const char* src =
      "function f(evt) { function f2() {} f2(),f3(); function f3() {} } "
      "function f4() {}";
  v8::Local<v8::Script> script =
      v8::Script::Compile(context, v8_str(env->GetIsolate(), src))
          .ToLocalChecked();
  script->Run(context).ToLocalChecked();
  CHECK(CompileRunChecked(env->GetIsolate(), "f()")->IsUndefined());

  i::Handle<i::Script> i_script(
      i::Script::cast(v8::Utils::OpenHandle(*script)->shared()->script()));

  const char* new_src =
      "function f(evt) { function f2() { return 1;} return f2() + f3(); "
      "function f3() { return 2; }  } function f4() {}";
  i::Handle<i::String> new_source =
      CcTest::i_isolate()->factory()->NewStringFromAsciiChecked(new_src);
  debug::LiveEditResult result;
  LiveEdit::PatchScript(i_script, new_source, &result);
  CHECK_EQ(result.status, debug::LiveEditResult::OK);
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "f()")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           3);

  const char* new_src2 = "function f(evt) { return 5; }";
  i::Handle<i::String> new_source2 =
      CcTest::i_isolate()->factory()->NewStringFromAsciiChecked(new_src2);
  LiveEdit::PatchScript(i_script, new_source2, &result);
  CHECK_EQ(result.status, debug::LiveEditResult::OK);
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "f()")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           5);
}

namespace {
void PatchFunctions(v8::Local<v8::Context> context, const char* source_a,
                    const char* source_b) {
  v8::Isolate* isolate = context->GetIsolate();
  v8::HandleScope scope(isolate);
  v8::Local<v8::Script> script_a =
      v8::Script::Compile(context, v8_str(isolate, source_a)).ToLocalChecked();
  script_a->Run(context).ToLocalChecked();
  i::Handle<i::Script> i_script_a(
      i::Script::cast(v8::Utils::OpenHandle(*script_a)->shared()->script()));

  i::Isolate* i_isolate = i_script_a->GetIsolate();
  debug::LiveEditResult result;
  LiveEdit::PatchScript(
      i_script_a, i_isolate->factory()->NewStringFromAsciiChecked(source_b),
      &result);
}
}  // anonymous namespace

TEST(LiveEditPatchFunctions) {
  LocalContext env;
  v8::HandleScope scope(env->GetIsolate());
  v8::Local<v8::Context> context = env.local();
  // Check that function is removed from compilation cache.
  i::FLAG_allow_natives_syntax = true;
  PatchFunctions(context, "42;", "%AbortJS('')");
  PatchFunctions(context, "42;", "239;");
  i::FLAG_allow_natives_syntax = false;

  // Basic test cases.
  PatchFunctions(context, "42;", "2;");
  PatchFunctions(context, "42;", "  42;");
  PatchFunctions(context, "42;", "42;");
  // Trivial return value change.
  PatchFunctions(context, "function foo() { return 1; }",
                 "function foo() { return 42; }");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "foo()")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           42);
  // It is expected, we do not reevaluate top level function.
  PatchFunctions(context, "var a = 1; function foo() { return a; }",
                 "var a = 3; function foo() { return a; }");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "foo()")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           1);
  // Throw exception since var b is not defined in original source.
  PatchFunctions(context, "var a = 1; function foo() { return a; }",
                 "var b = 4; function foo() { return b; }");
  {
    v8::TryCatch try_catch(env->GetIsolate());
    CompileRun("foo()");
    CHECK(try_catch.HasCaught());
  }
  // But user always can add new variable to function and use it.
  PatchFunctions(context, "var a = 1; function foo() { return a; }",
                 "var b = 4; function foo() { var b = 5; return b; }");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "foo()")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           5);
  // But user always can add new variable to function and use it.
  PatchFunctions(context, "var a = 1; function foo() { return a; }",
                 "var b = 4; function foo() { var a = 6; return a; }");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "foo()")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           6);

  PatchFunctions(context, "var a = 1; function foo() { return a; }",
                 "var d = (() => ({a:2}))(); function foo() { return d; }");
  {
    v8::TryCatch try_catch(env->GetIsolate());
    CompileRun("foo()");
    CHECK(try_catch.HasCaught());
  }

  PatchFunctions(context, "var a = 1; function foo() { return a; }",
                 "var b = 1; var a = 2; function foo() { return a; }");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "foo()")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           1);

  PatchFunctions(context, "var a = 1; function foo() { return a; }",
                 "var b = 1; var a = 2; function foo() { return b; }");
  {
    v8::TryCatch try_catch(env->GetIsolate());
    CompileRun("foo()");
    CHECK(try_catch.HasCaught());
  }

  PatchFunctions(context, "function foo() { var a = 1; return a; }",
                 "function foo() { var b = 1; return b; }");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "foo()")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           1);

  PatchFunctions(context, "var a = 3; function foo() { var a = 1; return a; }",
                 "function foo() { var b = 1; return a; }");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "foo()")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           3);

  PatchFunctions(context, "var a = 3; var c = 7; function foo() { return a; }",
                 "var b = 5; var a = 3; function foo() { return b; }");
  {
    v8::TryCatch try_catch(env->GetIsolate());
    CompileRun("foo()");
    CHECK(try_catch.HasCaught());
  }

  // Add argument.
  PatchFunctions(context, "function fooArgs(a1, b1) { return a1 + b1; }",
                 "function fooArgs(a2, b2, c2) { return a2 + b2 + c2; }");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "fooArgs(1,2,3)")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           6);

  i::FLAG_allow_natives_syntax = true;
  PatchFunctions(context,
                 "function foo(a, b) { return a + b; }; "
                 "%OptimizeFunctionOnNextCall(foo); foo(1,2);",
                 "function foo(a, b) { return a * b; };");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "foo(5,7)")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           35);
  i::FLAG_allow_natives_syntax = false;

  // Check inner function.
  PatchFunctions(
      context,
      "function foo(a,b) { function op(a,b) { return a + b } return op(a,b); }",
      "function foo(a,b) { function op(a,b) { return a * b } return op(a,b); "
      "}");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "foo(8,9)")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           72);

  // Update constructor.
  PatchFunctions(context,
                 "class Foo { constructor(a,b) { this.data = a + b; } };",
                 "class Foo { constructor(a,b) { this.data = a * b; } };");
  CHECK_EQ(CompileRunChecked(env->GetIsolate(), "new Foo(4,5).data")
               ->ToInt32(env->GetIsolate())
               ->Value(),
           20);
}

TEST(LiveEditPrettySimilarFeedbackMetadata) {
  const char* original_source =
      "function ChooseAnimal(a, b) {\n "
      "  if (a == 7 && b == 7) {\n"
      "    return;\n"
      "  }\n"
      "  return function Chooser() {\n"
      "    return 'Cat' + a;\n"
      "  };\n"
      "}\n"
      "var old_closure = ChooseAnimal(2, 3);";
  const char* updated_source =
      "function ChooseAnimal(a, b) {\n "
      "  if (a == 7 && b == 7) {\n"
      "    return;\n"
      "  }\n"
      "  return function Chooser() {\n"
      "    return 'Capybara' + b;\n"
      "  };\n"
      "}\n";

  LocalContext env;
  v8::HandleScope scope(env->GetIsolate());
  v8::Local<v8::Context> context = env.local();
  v8::Isolate* isolate = context->GetIsolate();
  v8::Local<v8::Script> script =
      v8::Script::Compile(context, v8_str(isolate, original_source))
          .ToLocalChecked();
  script->Run(context).ToLocalChecked();

  i::Handle<i::Script> i_script(
      i::Script::cast(v8::Utils::OpenHandle(*script)->shared()->script()));

  i::Isolate* i_isolate = i_script->GetIsolate();
  debug::LiveEditResult result;
  LiveEdit::PatchScript(
      i_script, i_isolate->factory()->NewStringFromAsciiChecked(updated_source),
      &result);

  CHECK_EQ(result.status, debug::LiveEditResult::OK);
  CompileRunChecked(env->GetIsolate(), "var new_closure = ChooseAnimal(3, 4);");
  v8::Local<v8::String> call_result =
      CompileRunChecked(env->GetIsolate(), "new_closure()").As<v8::String>();
  v8::String::Utf8Value new_result_utf8(env->GetIsolate(), call_result);
  CHECK_NOT_NULL(strstr(*new_result_utf8, "Capybara4"));
  call_result =
      CompileRunChecked(env->GetIsolate(), "old_closure()").As<v8::String>();
  v8::String::Utf8Value old_result_utf8(env->GetIsolate(), call_result);
  CHECK_NOT_NULL(strstr(*old_result_utf8, "Cat2"));
}

namespace {
void CheckCompareOneWay(i::Isolate* isolate, const char* s1, const char* s2) {
  std::vector<SourceChangeRange> diff_array;
  i::Handle<i::String> i_s1 = isolate->factory()->NewStringFromAsciiChecked(s1);
  i::Handle<i::String> i_s2 = isolate->factory()->NewStringFromAsciiChecked(s2);
  LiveEdit::CompareStrings(i_s1, i_s2, &diff_array);
  int pos1 = 0;
  int pos2 = 0;
  for (const auto& change : diff_array) {
    int similar_length = change.start_position - pos1;
    for (int i = 0; i < similar_length; ++i) {
      CHECK_EQ(i_s1->Get(pos1 + i), i_s2->Get(pos2 + i));
    }
    pos1 = change.end_position;
    pos2 = change.new_end_position;
  }
  int similar_length = i_s1->length() - pos1;
  for (int i = 0; i < similar_length; ++i) {
    CHECK_EQ(i_s1->Get(pos1 + i), i_s2->Get(pos2 + i));
  }
}

void CheckCompareOneWayPlayWithLF(i::Isolate* isolate, const char* s1,
                                  const char* s2) {
  std::string s1_one_line(s1);
  std::replace(s1_one_line.begin(), s1_one_line.end(), '\n', ' ');
  std::string s2_one_line(s2);
  std::replace(s2_one_line.begin(), s2_one_line.end(), '\n', ' ');
  CheckCompareOneWay(isolate, s1, s2);
  CheckCompareOneWay(isolate, s1_one_line.c_str(), s2);
  CheckCompareOneWay(isolate, s1, s2_one_line.c_str());
  CheckCompareOneWay(isolate, s1_one_line.c_str(), s2_one_line.c_str());
}

void CheckCompare(i::Isolate* isolate, const char* s1, const char* s2) {
  CheckCompareOneWayPlayWithLF(isolate, s1, s2);
  CheckCompareOneWayPlayWithLF(isolate, s2, s1);
}
}  // anonymous namespace

// ex debug-liveedit-diff.js
TEST(LiveEditDiff) {
  v8::HandleScope handle_scope(CcTest::isolate());
  CheckCompare(CcTest::i_isolate(), "", "");
  CheckCompare(CcTest::i_isolate(), "a", "b");
  CheckCompare(CcTest::i_isolate(),
               "yesterday\nall\nmy\ntroubles\nseemed\nso\nfar\naway",
               "yesterday\nall\nmy\ntroubles\nseem\nso\nfar\naway");
  CheckCompare(CcTest::i_isolate(),
               "yesterday\nall\nmy\ntroubles\nseemed\nso\nfar\naway",
               "\nall\nmy\ntroubles\nseemed\nso\nfar\naway");
  CheckCompare(CcTest::i_isolate(),
               "yesterday\nall\nmy\ntroubles\nseemed\nso\nfar\naway",
               "all\nmy\ntroubles\nseemed\nso\nfar\naway");
  CheckCompare(CcTest::i_isolate(),
               "yesterday\nall\nmy\ntroubles\nseemed\nso\nfar\naway",
               "yesterday\nall\nmy\ntroubles\nseemed\nso\nfar\naway\n");
  CheckCompare(CcTest::i_isolate(),
               "yesterday\nall\nmy\ntroubles\nseemed\nso\nfar\naway",
               "yesterday\nall\nmy\ntroubles\nseemed\nso\n");
}

TEST(LiveEditCompileError) {
  const char* original_source =
      "var something1 = 25; \n"
      " function ChooseAnimal() { return          'Cat';          } \n"
      " ChooseAnimal.Helper = function() { return 'Help!'; }\n";
  const char* updated_source =
      "var something1 = 25; \n"
      " function ChooseAnimal() { return          'Cap' + ) + 'bara';          "
      "} \n"
      " ChooseAnimal.Helper = function() { return 'Help!'; }\n";

  LocalContext env;
  v8::HandleScope scope(env->GetIsolate());
  v8::Local<v8::Context> context = env.local();
  v8::Isolate* isolate = context->GetIsolate();
  v8::Local<v8::Script> script =
      v8::Script::Compile(context, v8_str(isolate, original_source))
          .ToLocalChecked();
  script->Run(context).ToLocalChecked();

  i::Handle<i::Script> i_script(
      i::Script::cast(v8::Utils::OpenHandle(*script)->shared()->script()));

  i::Isolate* i_isolate = i_script->GetIsolate();
  debug::LiveEditResult result;
  LiveEdit::PatchScript(
      i_script, i_isolate->factory()->NewStringFromAsciiChecked(updated_source),
      &result);
  CHECK_EQ(result.status, debug::LiveEditResult::COMPILE_ERROR);
  CHECK_EQ(result.line_number, 2);
  CHECK_EQ(result.column_number, 51);
  v8::String::Utf8Value result_message(env->GetIsolate(), result.message);
  CHECK_NOT_NULL(
      strstr(*result_message, "Uncaught SyntaxError: Unexpected token )"));

  {
    v8::Local<v8::String> result =
        CompileRunChecked(env->GetIsolate(), "ChooseAnimal()").As<v8::String>();
    v8::String::Utf8Value new_result_utf8(env->GetIsolate(), result);
    CHECK_NOT_NULL(strstr(*new_result_utf8, "Cat"));
  }
}

TEST(LiveEditUpdateConstLiteral) {
  const char* original_source = "function foo() { return 'a' + 'b'; }";
  const char* updated_source = "function foo() { return 'c' + 'b'; }";
  LocalContext env;
  v8::HandleScope scope(env->GetIsolate());
  v8::Local<v8::Context> context = env.local();
  v8::Isolate* isolate = context->GetIsolate();
  v8::Local<v8::Script> script =
      v8::Script::Compile(context, v8_str(isolate, original_source))
          .ToLocalChecked();
  script->Run(context).ToLocalChecked();
  i::Handle<i::Script> i_script(
      i::Script::cast(v8::Utils::OpenHandle(*script)->shared()->script()));
  i::Isolate* i_isolate = i_script->GetIsolate();
  debug::LiveEditResult result;
  LiveEdit::PatchScript(
      i_script, i_isolate->factory()->NewStringFromAsciiChecked(updated_source),
      &result);
  CHECK_EQ(result.status, debug::LiveEditResult::OK);
  {
    v8::Local<v8::String> result =
        CompileRunChecked(env->GetIsolate(), "foo()").As<v8::String>();
    v8::String::Utf8Value new_result_utf8(env->GetIsolate(), result);
    CHECK_NOT_NULL(strstr(*new_result_utf8, "cb"));
  }
}

TEST(LiveEditFunctionExpression) {
  const char* original_source =
      "(function() {\n "
      "  return 'Cat';\n"
      "})\n";
  const char* updated_source =
      "(function() {\n "
      "  return 'Capy' + 'bara';\n"
      "})\n";
  LocalContext env;
  v8::HandleScope scope(env->GetIsolate());
  v8::Local<v8::Context> context = env.local();
  v8::Isolate* isolate = context->GetIsolate();
  v8::Local<v8::Script> script =
      v8::Script::Compile(context, v8_str(isolate, original_source))
          .ToLocalChecked();
  v8::Local<v8::Function> f =
      script->Run(context).ToLocalChecked().As<v8::Function>();
  i::Handle<i::Script> i_script(
      i::Script::cast(v8::Utils::OpenHandle(*script)->shared()->script()));
  i::Isolate* i_isolate = i_script->GetIsolate();
  debug::LiveEditResult result;
  LiveEdit::PatchScript(
      i_script, i_isolate->factory()->NewStringFromAsciiChecked(updated_source),
      &result);
  CHECK_EQ(result.status, debug::LiveEditResult::OK);
  {
    v8::Local<v8::String> result =
        f->Call(context, context->Global(), 0, nullptr)
            .ToLocalChecked()
            .As<v8::String>();
    v8::String::Utf8Value new_result_utf8(env->GetIsolate(), result);
    CHECK_NOT_NULL(strstr(*new_result_utf8, "Capybara"));
  }
}

TEST(LiveEditSyntaxError) {
  const char* original_source = "function foo() {}";
  const char* updated_source = "function foo() { return a # b; }";
  LocalContext env;
  v8::HandleScope scope(env->GetIsolate());
  v8::Local<v8::Context> context = env.local();
  v8::Isolate* isolate = context->GetIsolate();
  v8::Local<v8::Script> script =
      v8::Script::Compile(context, v8_str(isolate, original_source))
          .ToLocalChecked();
  script->Run(context).ToLocalChecked();
  i::Handle<i::Script> i_script(
      i::Script::cast(v8::Utils::OpenHandle(*script)->shared()->script()));
  i::Isolate* i_isolate = i_script->GetIsolate();
  debug::LiveEditResult result;
  LiveEdit::PatchScript(
      i_script, i_isolate->factory()->NewStringFromAsciiChecked(updated_source),
      &result);
  CHECK_EQ(result.status, debug::LiveEditResult::COMPILE_ERROR);
  CHECK_EQ(result.line_number, 1);
  CHECK_EQ(result.column_number, 26);
}
}  // namespace internal
}  // namespace v8
