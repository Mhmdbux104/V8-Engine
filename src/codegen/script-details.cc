// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/codegen/script-details.h"

#include "src/roots/roots-inl.h"

namespace v8 {
namespace internal {

FixedArray ScriptDetails::GetHostDefinedOptions(Isolate* isolate) const {
  Handle<FixedArray> options;
  if (!host_defined_options.ToHandle(&options)) {
    return ReadOnlyRoots(isolate).empty_fixed_array();
  }
  return *options;
}

}  // namespace internal
}  // namespace v8
