// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/visitor.h"
#include "include/cppgc/trace-trait.h"

namespace cppgc {
namespace internal {

namespace {

class TestVisitor final : public VisitorBase {
 protected:
  void Visit(const void* t, TraceDescriptor desc) final {}
};

}  // namespace

}  // namespace internal
}  // namespace cppgc
