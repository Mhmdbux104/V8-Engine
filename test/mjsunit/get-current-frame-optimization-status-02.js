// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --sparkplug --no-always-sparkplug --maglev --turbofan
// Flags: --no-always-turbofan --allow-natives-syntax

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
for (let i = 0; i < 10000; ++i) {
  status = %GetCurrentFrameOptimizationStatus();
  assertFalse(currentFrameIsInterpreted(status));
  assertTrue(currentFrameIsBaseline(status) || currentFrameIsMaglevved(status)
      || currentFrameIsTurboFanned(status));
  if (currentFrameIsMaglevved(status)) {
    gotMaglevved = true;
  }
  if (currentFrameIsTurboFanned(status)) {
    gotTurbofanned = true;
    break;
  }
}

// Now we cannot execute anything too exciting without causing the top level
// code to deopt. E.g., we cannot call any functions.

// This will deopt but it's fine, the test is over.
assertTrue(gotMaglevved);
assertTrue(gotTurbofanned);
