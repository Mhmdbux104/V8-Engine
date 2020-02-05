// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TRACING_TRACE_CATEGORIES_H_
#define V8_TRACING_TRACE_CATEGORIES_H_

#include "src/base/base-export.h"

#define PERFETTO_TRACK_EVENT_NAMESPACE v8
#define PERFETTO_TRACK_EVENT_EXPORT V8_BASE_EXPORT
#define PERFETTO_ENABLE_LEGACY_TRACE_EVENTS 1

#include "perfetto/tracing.h"

// List of categories used by built-in V8 trace events.
// clang-format off
PERFETTO_DEFINE_CATEGORIES(
    // TODO(skyostil): Remove unused categories.
    PERFETTO_CATEGORY(V8.HandleInterrupts),
    PERFETTO_CATEGORY(devtools.timeline),
    PERFETTO_CATEGORY(v8),
    PERFETTO_CATEGORY(v8.compile),
    PERFETTO_CATEGORY(v8.console),
    PERFETTO_CATEGORY(v8.execute),
    PERFETTO_CATEGORY(v8.gc),
    PERFETTO_CATEGORY(v8.gc_stats),
    PERFETTO_CATEGORY(v8.ic_stats),
    PERFETTO_CATEGORY(v8.runtime),
    PERFETTO_CATEGORY(v8.runtime_stats),
    PERFETTO_CATEGORY(v8.wasm),
    // TODO(skyostil): Figure out how to represent multiple categories.
    {"devtools.timeline,v8"},
    // TODO(skyostil): Figure out how to represent categories with hyphens.
    {"v8-cat"},
    // TODO(skyostil): Figure out how to represent disabled-by-default
    // categories.
    {"disabled-by-default-devtools.timeline"},
    {"disabled-by-default-v8"},
    {"disabled-by-default-v8.compile"},
    {"disabled-by-default-v8.cpu_profiler"},
    {"disabled-by-default-v8.gc"},
    {"disabled-by-default-v8.gc_stats"},
    {"disabled-by-default-v8.ic_stats"},
    {"disabled-by-default-v8.runtime"},
    {"disabled-by-default-v8.runtime_stats"},
    {"disabled-by-default-v8.turbofan,disabled-by-default-v8.wasm"},
    {"disabled-by-default-v8.wasm"},
    // TODO(skyostil): Separate test-only categories.
    PERFETTO_CATEGORY(cat),
    PERFETTO_CATEGORY(v8.Test2));
// clang-format on

#endif  // V8_TRACING_TRACE_CATEGORIES_H_
