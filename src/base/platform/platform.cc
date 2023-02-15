// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <math.h>

#include "include/v8-platform.h"

namespace v8 {

int64_t Platform::CurrentClockTimeMilliseconds() {
  return floor(CurrentClockTimeMillis());
}

}  // namespace v8
