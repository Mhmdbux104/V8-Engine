// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/maglev-graph-labeller.h"

namespace v8 {
namespace internal {
namespace maglev {

[[clang::always_destroy]]
thread_local MaglevGraphLabeller thread_graph_labeller;

}  // namespace maglev
}  // namespace internal
}  // namespace v8
