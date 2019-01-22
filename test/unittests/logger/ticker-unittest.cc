// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

#include "src/logger/profiler.h"
#include "src/logger/ticker.h"

namespace v8 {
namespace internal {

typedef TestWithIsolate TickerWithIsolate;

TEST_F(TickerWithIsolate, blerp) {
  const int interval = 1000;
  Ticker ticker(i_isolate(), interval);
  Profiler profiler(i_isolate());

  ticker.SetProfiler(&profiler);
  ticker.ClearProfiler();
}

}  // namespace internal
}  // namespace v8
