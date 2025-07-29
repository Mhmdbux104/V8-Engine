// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/assembler.h"

#include "src/builtins/builtins.h"
#include "src/execution/isolate.h"
#include "src/objects/heap-object-inl.h"

namespace v8::internal::compiler::turboshaft {

Handle<Code> BuiltinCodeHandle(Builtin builtin, Isolate* isolate) {
  return isolate->builtins()->code_handle(builtin);
}

void CanonicalizeEmbeddedBuiltinsConstantIfNeededImpl(
    Isolate* isolate, Handle<HeapObject> object) {
  DCHECK_NOT_NULL(isolate);
  DCHECK(isolate->IsGeneratingEmbeddedBuiltins());

  // This must be called on the main thread so that the builtins constant
  // indices are reproducible from run to run of mksnapshot.
  // DCHECK_EQ(ThreadId::Current(), isolate->thread_id());
  RootIndex dummy_root;
  Builtin dummy_builtin;
  if (!isolate->roots_table().IsRootHandle(object, &dummy_root) &&
      !isolate->builtins()->IsBuiltinHandle(object, &dummy_builtin) &&
      !IsInstructionStream(*object)) {
    // std::cout << "Canonicalizing handle: " << std::hex << object << std::dec
    // << std::endl;
    isolate->builtins_constants_table_builder()->AddObject(object);
  }
}

}  // namespace v8::internal::compiler::turboshaft
