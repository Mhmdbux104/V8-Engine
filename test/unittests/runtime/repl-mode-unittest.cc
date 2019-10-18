// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/v8.h"
#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

#include "src/objects/js-objects.h"
#include "src/runtime/repl-mode.h"

namespace v8 {
namespace internal {

using REPLModeTest = TestWithNativeContext;

namespace {

Handle<String> str(Isolate* isolate, const char* in_str) {
  return isolate->factory()->NewStringFromAsciiChecked(in_str);
}

struct Result {
  bool threw;
  Handle<Object> return_value;
};

Result DeclareLetUndefined(Isolate* isolate, const char* name) {
  MaybeHandle<Object> result =
      REPLMode::DeclareLet(isolate, str(isolate, name),
                           ReadOnlyRoots(isolate).undefined_value_handle());
  if (result.is_null()) return {true, Handle<Object>()};
  return {false, result.ToHandleChecked()};
}

bool DeclareLetTheHole(Isolate* isolate, const char* name) {
  MaybeHandle<Object> result =
      REPLMode::DeclareLet(isolate, str(isolate, name),
                           ReadOnlyRoots(isolate).the_hole_value_handle());
  return !result.is_null();
}

Result Load(Isolate* isolate, const char* name) {
  MaybeHandle<Object> result = REPLMode::LoadLet(isolate, str(isolate, name));
  if (result.is_null()) return {true, Handle<Object>()};
  return {false, result.ToHandleChecked()};
}

Result Store(Isolate* isolate, const char* name, Handle<Object> value,
             bool hole_check) {
  MaybeHandle<Object> result =
      REPLMode::StoreLet(isolate, str(isolate, name), value, hole_check);
  if (result.is_null()) return {true, Handle<Object>()};
  return {false, result.ToHandleChecked()};
}

// Check if a let is declared on the object.
bool REPLModeObjectHasName(Isolate* isolate, const char* name) {
  Handle<JSObject> global_repl_object = isolate->global_repl_object();
  return JSReceiver::HasOwnProperty(global_repl_object, str(isolate, name))
      .ToChecked();
}

// Get a let var (must exist).
Handle<Object> REPLModeObjectGetValue(Isolate* isolate, const char* name) {
  Handle<JSObject> global_repl_object = isolate->global_repl_object();
  return JSObject::GetProperty(isolate, global_repl_object, name)
      .ToHandleChecked();
}

// Lookup in the ScriptContextTable (must exist).
Handle<Object> GetFromScriptContextTable(Isolate* isolate, const char* name) {
  Handle<JSGlobalObject> global = isolate->global_object();
  Handle<ScriptContextTable> script_contexts(
      global->native_context().script_context_table(), isolate);
  ScriptContextTable::LookupResult lookup_result;
  if (ScriptContextTable::Lookup(isolate, *script_contexts, *str(isolate, name),
                                 &lookup_result)) {
    Handle<Context> script_context = ScriptContextTable::GetContext(
        isolate, script_contexts, lookup_result.context_index);

    return handle(script_context->get(lookup_result.slot_index), isolate);
  }
  return Handle<Object>();
}

// Get a global property (must exist).
Handle<Object> GetGlobal(Isolate* isolate, const char* name) {
  Handle<JSGlobalObject> global = isolate->global_object();
  return Object::GetProperty(isolate, global, str(isolate, name))
      .ToHandleChecked();
}

}  // namespace

TEST_F(REPLModeTest, DeclareIsIdempotent) {
  DeclareLetUndefined(isolate(), "a");
  EXPECT_TRUE(REPLModeObjectHasName(isolate(), "a"));
  // Re-adding a variable is fine.
  DeclareLetUndefined(isolate(), "a");
  ASSERT_TRUE(REPLModeObjectHasName(isolate(), "a"));

  Handle<Object> result = REPLModeObjectGetValue(isolate(), "a");
  ASSERT_TRUE(result->IsUndefined(isolate()));

  // Re-declaring as the hole has no effect.
  DeclareLetTheHole(isolate(), "a");
  ASSERT_TRUE(result->IsUndefined(isolate()));
}

TEST_F(REPLModeTest, DeclareClashes) {
  // Declare should fail if a non-REPL let already exists.
  RunJS("let b = 2;");
  ASSERT_TRUE(DeclareLetUndefined(isolate(), "b").threw);
  isolate()->clear_pending_exception();
  ASSERT_FALSE(REPLModeObjectHasName(isolate(), "b"));

  RunJS("var c = 2;");
  ASSERT_TRUE(DeclareLetUndefined(isolate(), "c").threw);
  isolate()->clear_pending_exception();
  ASSERT_FALSE(REPLModeObjectHasName(isolate(), "c"));
}

TEST_F(REPLModeTest, DeclareReturnsUndefined) {
  ASSERT_FALSE(REPLModeObjectHasName(isolate(), "a"));
  Result r = DeclareLetUndefined(isolate(), "a");
  ASSERT_FALSE(r.threw);
  ASSERT_TRUE(r.return_value->IsUndefined());
}

TEST_F(REPLModeTest, LoadChecksGlobal) {
  ASSERT_TRUE(Load(isolate(), "a").threw);
  isolate()->clear_pending_exception();

  RunJS("var a = null;");
  ASSERT_TRUE(Load(isolate(), "a").return_value->IsNull());
}

TEST_F(REPLModeTest, LoadChecksScriptContextTable) {
  ASSERT_TRUE(Load(isolate(), "a").threw);
  isolate()->clear_pending_exception();

  RunJS("const a = null;");
  ASSERT_TRUE(Load(isolate(), "a").return_value->IsNull());
}

TEST_F(REPLModeTest, LoadThrowsOnHole) {
  DeclareLetTheHole(isolate(), "a");
  ASSERT_TRUE(Load(isolate(), "a").threw);
}

TEST_F(REPLModeTest, LoadGetsUndefined) {
  DeclareLetUndefined(isolate(), "a");
  ASSERT_TRUE(Load(isolate(), "a").return_value->IsUndefined());
}

TEST_F(REPLModeTest, DeclaredStoreGoesToObject) {
  DeclareLetUndefined(isolate(), "a");
  Store(isolate(), "a", ReadOnlyRoots(isolate()).null_value_handle(), false);
  ASSERT_TRUE(REPLModeObjectHasName(isolate(), "a"));
  ASSERT_TRUE(REPLModeObjectGetValue(isolate(), "a")->IsNull());
}

TEST_F(REPLModeTest, UndeclaredStoreGoesToScriptContextTable) {
  RunJS("let a = 1;");

  Store(isolate(), "a", ReadOnlyRoots(isolate()).null_value_handle(), false);
  ASSERT_FALSE(REPLModeObjectHasName(isolate(), "a"));

  ASSERT_TRUE(GetFromScriptContextTable(isolate(), "a")->IsNull());
}

TEST_F(REPLModeTest, VarStoreGoesToGlobal) {
  RunJS("var a = 1;");

  Store(isolate(), "a", ReadOnlyRoots(isolate()).null_value_handle(), false);
  ASSERT_FALSE(REPLModeObjectHasName(isolate(), "a"));

  ASSERT_TRUE(GetGlobal(isolate(), "a")->IsNull());
}

TEST_F(REPLModeTest, REPLLetsInvisibleToNonREPLScript) {
  DeclareLetUndefined(isolate(), "a");
  Store(isolate(), "a", ReadOnlyRoots(isolate()).null_value_handle(), false);
  ASSERT_TRUE(REPLModeObjectHasName(isolate(), "a"));

  RunJS("(() => { try { a; } catch { return null; } return undefined; })();")
      ->IsNull();
}

}  // namespace internal
}  // namespace v8
