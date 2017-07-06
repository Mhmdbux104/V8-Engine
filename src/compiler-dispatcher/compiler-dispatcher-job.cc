// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler-dispatcher/compiler-dispatcher-job.h"

#include "src/compiler-dispatcher/unoptimized-compile-job.h"

namespace v8 {
namespace internal {

#define DEFINE_CAST(NAME)                                         \
  const NAME##Job* CompilerDispatcherJob::As##NAME##Job() const { \
    DCHECK_EQ(type(), k##NAME);                                   \
    return static_cast<const NAME##Job*>(this);                   \
  }
COMPILER_DISPATCHER_JOB_TYPE_LIST(DEFINE_CAST)
#undef DEFINE_CAST

}  // namespace internal
}  // namespace v8
