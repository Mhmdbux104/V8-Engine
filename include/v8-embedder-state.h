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

enum class EmbedderStateTag : uint8_t {
  EMPTY = 0,
  IDLE = 1,
  // embedder can define any state in between
  OTHER = UINT8_MAX,
};

class V8_EXPORT EmbedderState {
 public:
  EmbedderState(Isolate* isolate, Local<v8::Context> context,
                EmbedderStateTag tag);

  ~EmbedderState();

  void SetEmbedderState(Local<v8::Context> context, EmbedderStateTag tag);

  EmbedderStateTag GetState() { return tag_; }

  void* GetRawEmbedderContext();

 private:
  Isolate* isolate_;
  EmbedderStateTag tag_;
  CopyablePersistentTraits<v8::Context>::CopyablePersistent context_;
  EmbedderState* previous_embedder_state_;
};

}  // namespace v8

#endif  // INCLUDE_V8_EMBEDDER_STATE_H_
