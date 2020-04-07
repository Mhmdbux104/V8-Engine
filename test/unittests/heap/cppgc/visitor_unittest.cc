// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/visitor.h"
#include "include/cppgc/garbage-collected.h"
#include "include/cppgc/trace-trait.h"
#include "src/base/macros.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace cppgc {
namespace internal {

namespace {

class GCed : public GarbageCollected<GCed> {
 public:
  static size_t trace_callcount;

  GCed() { trace_callcount = 0; }

  virtual void Trace(cppgc::Visitor* visitor) { trace_callcount++; }
};

size_t GCed::trace_callcount;

class GCedMixin : public GarbageCollectedMixin {};

class OtherPayload {
 public:
  explicit OtherPayload(char c) : c_(c) { USE(c_); }
  virtual char GetChar() const { return c_; }

 private:
  char c_;
};

class GCedMixinApplication : public GCed,
                             public OtherPayload,
                             public GCedMixin {
  USING_GARBAGE_COLLECTED_MIXIN();

 public:
  GCedMixinApplication() : OtherPayload('c') {}

  void Trace(cppgc::Visitor* visitor) override {
    GCed::Trace(visitor);
    GCedMixin::Trace(visitor);
  }
};

class DispatchingVisitor final : public VisitorBase {
 protected:
  void Visit(const void* t, TraceDescriptor desc) final {
    desc.callback(this, desc.base_object_payload);
  }
};

}  // namespace

TEST(VisitorTest, DispatchTraceGCed) {
  GCed gced;
  Member<GCed> ref(&gced);
  DispatchingVisitor visitor;
  EXPECT_EQ(0u, GCed::trace_callcount);
  visitor.Trace(ref);
  EXPECT_EQ(1u, GCed::trace_callcount);
}

TEST(VisitorTest, DispatchTraceGCedMixin) {
  GCedMixinApplication gced_mixin_app;
  GCedMixin* gced_mixin = static_cast<GCedMixin*>(&gced_mixin_app);
  // Ensure that we indeed test dispatching an inner object.
  EXPECT_NE(static_cast<void*>(&gced_mixin_app), gced_mixin);
  Member<GCedMixin> ref(gced_mixin);
  DispatchingVisitor visitor;
  EXPECT_EQ(0u, GCed::trace_callcount);
  visitor.Trace(ref);
  EXPECT_EQ(1u, GCed::trace_callcount);
}

}  // namespace internal
}  // namespace cppgc
