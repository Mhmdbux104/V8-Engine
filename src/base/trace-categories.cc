// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/trace-categories.h"

#ifdef V8_USE_PERFETTO
PERFETTO_TRACK_EVENT_STATIC_STORAGE();
#endif  // V8_USE_PERFETTO