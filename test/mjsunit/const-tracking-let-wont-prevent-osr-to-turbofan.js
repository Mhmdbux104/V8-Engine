// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax
// Flags: --turbofan --no-always-turbofan
// Flags: --maglev --no-stress-opt
// Flags: --no-baseline-batch-compilation --use-osr
// Flags: --concurrent-osr --concurrent-recompilation
// Flags: --osr-from-maglev --concurrent-osr --concurrent-recompilation
// Flags: --always-osr-from-maglev


let a = 0;
var keep_going = 100000;  // A counter to avoid test hangs on failure.

function f() {
  let reached_tf = false;
  let prev_status = 0;
  while (!reached_tf && --keep_going) {
    a = a + 1;
    // This loop should trigger OSR.
    reached_tf = %CurrentFrameIsTurbofan();
    let status = %GetOptimizationStatus(f);
    if (status !== prev_status) { // FIXME: make this less spammy
      let p = []
      for (let k in V8OptimizationStatus) {
        if (V8OptimizationStatus[k] & status) {
          p.push(k);
        }
      }
      print(p.join(","));
      prev_status = status;
    }
  }
}

//%PrepareFunctionForOptimization(f); // Adding this does weird stuff!
// Then it won't even optimize to maglev
// FIXME: find out what's up with that
f();

/*function g() {
  assertTrue(%IsTurbofanEnabled());
  f();
  assertTrue(keep_going > 0);
}
%NeverOptimizeFunction(g);

g();*/
