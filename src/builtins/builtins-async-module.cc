// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils.h"
#include "src/handles/global-handles.h"
#include "src/handles/handles-inl.h"
#include "src/objects/module.h"
#include "src/objects/objects.h"
#include "src/objects/source-text-module.h"

#include "src/objects/oddball.h"

namespace v8 {
namespace internal {

BUILTIN(CallAsyncModuleFulfilled) {
  HandleScope handle_scope(isolate);
  Handle<SourceTextModule> module(
      isolate->global_handles()->Create(*args.at<SourceTextModule>(0)));
  SourceTextModule::AsyncModuleExecutionFulfilled(isolate, module);
  return ReadOnlyRoots(isolate).undefined_value();
}

BUILTIN(CallAsyncModuleRejected) {
  HandleScope handle_scope(isolate);

  // Arguments should be a SourceTextModule and an exception object.
  DCHECK_EQ(args.length(), 2);
  Handle<SourceTextModule> module(
      isolate->global_handles()->Create(*args.at<SourceTextModule>(0)));
  Handle<Object> exception(args.at(1));
  SourceTextModule::AsyncModuleExecutionRejected(isolate, module, exception);
  return ReadOnlyRoots(isolate).undefined_value();
}

}  // namespace internal
}  // namespace v8
