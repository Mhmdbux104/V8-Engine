// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASELINE_BASELINE_OPTIMIZER_H_
#define V8_BASELINE_BASELINE_OPTIMIZER_H_

#include "src/execution/isolate.h"
#include "src/handles/handles.h"

namespace v8 {
namespace internal {
namespace baseline {

class BaselineOptimizer {
 public:
  explicit BaselineOptimizer(Isolate* isolate, DirectHandle<Code> code,
                             Handle<FeedbackVector> feedback_vector);

  void OptimizeBaselineCode();

  class RelocInfoData {
   public:
    explicit RelocInfoData(int feedback_slot_index, InlineCacheHint hint) {
      DCHECK_EQ(sizeof(InlineCacheHint), 8);
      data_ = feedback_slot_index << 8 | static_cast<int>(hint);
      DCHECK_EQ(data_ >> 8, feedback_slot_index);
    }

    explicit RelocInfoData(int reloc_info_data) : data_(reloc_info_data) {}

    int data() const { return data_; }
    int feedback_slot_index() const { return data_ >> 8; }
    InlineCacheHint hint() const {
      return static_cast<InlineCacheHint>(data_ & 0xFF);
    }

   private:
    int data_;
  };

 private:
  Isolate* isolate_;
  DirectHandle<Code> code_;
  Handle<FeedbackVector> feedback_vector_;
};

}  // namespace baseline
}  // namespace internal
}  // namespace v8

#endif  // V8_BASELINE_BASELINE_OPTIMIZER_H_
