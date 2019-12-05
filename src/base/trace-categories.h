// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_TRACE_CATEGORIES_H_
#define V8_BASE_TRACE_CATEGORIES_H_

#ifdef V8_USE_PERFETTO

#include "src/base/base-export.h"

// TODO(skyostil): Figure out where this should go.
#define PERFETTO_TRACK_EVENT_NAMESPACE v8
#define PERFETTO_TRACK_EVENT_EXPORT V8_BASE_EXPORT
#include "perfetto/tracing.h"

PERFETTO_DEFINE_CATEGORIES(
    PERFETTO_CATEGORY(V8.HandleInterrupts), PERFETTO_CATEGORY(cat),
    PERFETTO_CATEGORY(devtools.timeline), PERFETTO_CATEGORY(v8),
    PERFETTO_CATEGORY(v8 - cat), PERFETTO_CATEGORY(v8.Test2),
    PERFETTO_CATEGORY(v8.compile), PERFETTO_CATEGORY(v8.execute),
    PERFETTO_CATEGORY(v8.gc), PERFETTO_CATEGORY(v8.runtime),
    PERFETTO_CATEGORY(v8.wasm))

#endif  // V8_USE_PERFETTO

#endif  // V8_BASE_TRACE_CATEGORIES_H_