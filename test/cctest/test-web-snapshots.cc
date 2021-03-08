// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/web-snapshot/web-snapshot.h"
#include "test/cctest/cctest-utils.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {

TEST(Minimal) {
  CcTest::InitializeVM();
  v8::Isolate* isolate = CcTest::isolate();
  v8::HandleScope scope(isolate);
  v8::Local<v8::Context> context = isolate->GetCurrentContext();

  CompileRun("var foo = {'key': 'lol'}");
  uint8_t* buffer = nullptr;
  size_t buffer_size = 0;
  {
    std::vector<std::string> exports;
    exports.push_back("foo");
    WebSnapshotSerializer serializer(isolate);
    CHECK(serializer.TakeSnapshot(context, exports, buffer, buffer_size));
    CHECK_NOT_NULL(buffer);
    CHECK_EQ(3, serializer.string_count());
    CHECK_EQ(1, serializer.map_count());
    CHECK_EQ(1, serializer.object_count());
    CHECK_EQ(0, serializer.function_count());
  }

  {
    v8::Local<v8::Context> new_context = CcTest::NewContext();
    v8::Context::Scope context_scope(new_context);
    WebSnapshotDeserializer deserializer(isolate);
    CHECK(deserializer.UseWebSnapshot(buffer, buffer_size));
    v8::Local<v8::String> result = CompileRun("foo.key").As<v8::String>();
    CHECK(result->Equals(new_context, v8_str("lol")).FromJust());
    CHECK_EQ(3, deserializer.string_count());
    CHECK_EQ(1, deserializer.map_count());
    CHECK_EQ(1, deserializer.object_count());
    CHECK_EQ(0, deserializer.function_count());
  }
}

}  // namespace internal
}  // namespace v8

// FIXME: test: objects where the same field contains a string and a smi

// FIXME: tests where the snapshot is hand-crafted (add helpers for that) and
// doesn't correspond to anything V8 would create.

// FIXME: arrays
// FIXME: global let shouldn't pollute the actual global object.. var should?
// FIXME: functions
// FIXME: prototypes and prototype maps
