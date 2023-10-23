// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --sparkplug --no-always-sparkplug --maglev --turbofan
// Flags: --no-always-turbofan --allow-natives-syntax --concurrent-recompilation

// Note: OSR from Maglev to Turbofan requires --concurrent-recompilation.

let status = %GetCurrentFrameOptimizationStatus();
assertTrue(currentFrameIsInterpreted(status));
assertFalse(currentFrameIsBaseline(status));
assertFalse(currentFrameIsMaglevved(status));
assertFalse(currentFrameIsTurboFanned(status));

// Need a back edge for OSR to happen:
for (let i = 0; i < 1; ++i) {
  if (i == 0) {
    %BaselineOsr();
  }
}

status = %GetCurrentFrameOptimizationStatus();
assertFalse(currentFrameIsInterpreted(status));
assertTrue(currentFrameIsBaseline(status));
assertFalse(currentFrameIsMaglevved(status));
assertFalse(currentFrameIsTurboFanned(status));

// Can't use %OptimizeOsr(); since there's no way to do
// %PrepareFunctionForOptimization(top_level). Instead, loop until we've tiered
// up to Turbofan.
let gotMaglevved = false;
let gotTurbofanned = false;
while (true) {
  status = %GetCurrentFrameOptimizationStatus();
  assertFalse(currentFrameIsInterpreted(status));
  assertTrue(currentFrameIsBaseline(status) || currentFrameIsMaglevved(status)
      || currentFrameIsTurboFanned(status));
  let isMaglevved = currentFrameIsMaglevved(status);
  let isTurbofanned = currentFrameIsTurboFanned(status);
  // The test will opt, deopt and opt again. We assert below that we reach the
  // top tiers at some point.
  gotMaglevved = gotMaglevved || isMaglevved;
  gotTurbofanned = gotTurbofanned || isTurbofanned;
  if (gotTurbofanned) {
    // This will deopt but it's fine, the test is over.
    break;
  }
}

assertTrue(gotMaglevved);
assertTrue(gotTurbofanned);
