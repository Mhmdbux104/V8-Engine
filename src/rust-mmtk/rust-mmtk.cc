// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/rust-mmtk/rust-mmtk.h"

namespace v8 {
namespace internal {

BumpAllocator* mmtk_mutator_;  // leaving a global reference

}  // namespace internal
}  // namespace v8
