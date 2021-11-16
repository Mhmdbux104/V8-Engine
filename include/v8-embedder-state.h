// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_EMBEDDER_STATE_H_
#define INCLUDE_V8_EMBEDDER_STATE_H_

#include "v8-context.h"            // NOLINT(build/include_directory)
#include "v8-internal.h"           // NOLINT(build/include_directory)
#include "v8-local-handle.h"       // NOLINT(build/include_directory)
#include "v8-persistent-handle.h"  // NOLINT(build/include_directory)

namespace v8 {

// A StateTag represents a possible state of the embedder.
enum class EmbedderStateTag : uint8_t {
  EMPTY = 0,
  // embedder can define any state in between
  OTHER = UINT8_MAX,
};

// An EmbedderState represents a possible state of the embedder
// for logging and profiling. Each state tag is linked to a Context by the
// embedder. Creating an EmbedderState object enters a state by pushing on the
// stack and destroying a EmbedderState object leaves a state by popping the
// current state from the stack.
class V8_EXPORT EmbedderState {
 public:
  EmbedderState(Isolate* isolate, Local<v8::Context> context,
                EmbedderStateTag tag);

  ~EmbedderState();

  EmbedderStateTag GetState() const { return tag_; }

  void* native_context_address() const { return native_context_address_; }

  void OnMoveEvent(void* from, void* to);

 private:
  // Declaring operator new and delete as deleted is not spec compliant.
  // Therefore declare them private instead to disable dynamic alloc
  void* operator new(size_t size);
  void* operator new[](size_t size);
  void operator delete(void*, size_t);
  void operator delete[](void*, size_t);

  void ProcessMoveEvent(void* from, void* to);

  Isolate* isolate_;
  EmbedderStateTag tag_;
  void* native_context_address_ = nullptr;
  EmbedderState* previous_embedder_state_;
};

}  // namespace v8

#endif  // INCLUDE_V8_EMBEDDER_STATE_H_
