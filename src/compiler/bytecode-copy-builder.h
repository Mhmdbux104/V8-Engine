// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_BYTECODE_COPY_BUILDER_H_
#define V8_COMPILER_BYTECODE_COPY_BUILDER_H_

#include "src/compiler/js-heap-broker.h"
#include "src/feedback-vector.h"
#include "src/objects/shared-function-info.h"
#include "src/utils.h"

namespace v8 {
namespace internal {

namespace interpreter {
class BytecodeArrayIterator;
}

class SourcePositionTableIterator;
namespace compiler {

class JSHeapBroker;

// The heap copy reducer makes sure that the relevant heap data referenced
// by handles embedded in the graph is copied to the heap broker.
// TODO(jarin) This is just a temporary solution until the graph uses only
// ObjetRef-derived reference to refer to the heap data.
class BytecodeCopyBuilder {
 public:
  explicit BytecodeCopyBuilder(JSHeapBroker* broker,
                               Handle<SharedFunctionInfo> info,
                               Handle<FeedbackVector> feedback,
                               Handle<JSFunction> closure);

  void ProcessFunction();

 private:
  JSHeapBroker* broker();

  struct FunctionInlineInfo {
    Handle<SharedFunctionInfo> info_;
    Handle<FeedbackVector> feedback_;
    Handle<JSFunction> closure_;
  };

  void IterateFeedback(FunctionInlineInfo inline_info, int level = 0);
  void IterateContext(Handle<JSFunction> closure);
  JSFunctionRef CopyCurrentFunction(Handle<JSFunction> function);
  bool ShouldCopyFunction(FunctionInlineInfo inline_info) const;

  JSHeapBroker* broker_;

  Handle<BytecodeArray> bytecode_array_;

  FunctionInlineInfo current_;

  const int kMaxCopyingRecursionLevel = 3;
  int cumulative_count_ = 0;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_BYTECODE_COPY_BUILDER_H_
