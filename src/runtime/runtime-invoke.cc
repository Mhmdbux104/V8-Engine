// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/arguments-inl.h"
#include "src/runtime/runtime-utils.h"

namespace v8 {
namespace internal {

RUNTIME_FUNCTION(Runtime_InvokeDynamic) {
  DCHECK_EQ(1, args.length());
  CONVERT_ARG_HANDLE_CHECKED(String, arg_string, 0);

  std::string params(arg_string->ToCString().get());
  int result = isolate->dynamic_function()->invoke(params.c_str());

  return Smi::FromInt(result);
}

}  // namespace internal
}  // namespace v8
