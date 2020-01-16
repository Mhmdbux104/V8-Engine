// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_EMBEDDER_SAMPLING_H_
#define V8_HEAP_EMBEDDER_SAMPLING_H_

#include <memory>
#include <vector>

namespace v8 {

class EmbedderMemoryDelegate;

namespace internal {

class Isolate;

class EmbedderSampler final {
 public:
  explicit EmbedderSampler(Isolate* isolate, double sample_interval);

  void Start();
  void StopAfterNextInvocation();

  void AddEmbedderMemberDelegate(
      std::unique_ptr<v8::EmbedderMemoryDelegate> delegate);

  Isolate* isolate() const { return isolate_; }

 private:
  class Task;

  void Schedule();

  Isolate* isolate_;
  const double sample_interval_;
  bool should_schedule_ = false;
  std::vector<std::unique_ptr<EmbedderMemoryDelegate>> delegates_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_EMBEDDER_SAMPLING_H_
