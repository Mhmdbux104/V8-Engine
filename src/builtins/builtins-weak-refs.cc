// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-inl.h"
// #include "src/builtins/builtins.h"
// #include "src/conversions.h"
// #include "src/counters.h"
// #include "src/objects-inl.h"

namespace v8 {
namespace internal {


BUILTIN(WeakFactoryConstructor) {
  printf("In the builtin, yay\n");
  return nullptr;
}


}  // namespace internal
}  // namespace v8
