// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/builtin-deserializer.h"

#include "src/snapshot/snapshot.h"

namespace v8 {
namespace internal {

void BuiltinDeserializer::InitializeAndReserveSpace(Isolate* isolate) {
  Initialize(isolate);
  if (!ReserveSpace()) V8::FatalProcessOutOfMemory("BuiltinDeserializer");
}

bool BuiltinDeserializer::DeserializeAllBuiltins() {
  DCHECK(!AllowHeapAllocation::IsAllowed());

  isolate()->builtins()->IterateBuiltins(this);
  PostProcessDeferredBuiltinReferences();

  return true;
}

}  // namespace internal
}  // namespace v8
