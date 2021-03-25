// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --sparkplug --no-always-sparkplug --use-osr

%NeverOptimizeFunction(f);

function f() {
  var sum = 0;
  for (var i = 0; i <= 1000; i++) {
    sum += i;
    // Naive check until we have an intrinsic for OSR to baseline.
    if (i > 100) assertTrue(isBaseline(f));
  }
  return sum;
}


assertEquals(500500, f());
