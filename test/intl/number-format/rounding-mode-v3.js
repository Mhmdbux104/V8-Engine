// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-number-format-v3

let validRoundingMode = [
    "halfUp",
    "halfEven",
    "halfDown",
    "ceiling",
    "floor",
    "up",
    "down",
];

let invalidRoundingMode = [
    "halfup",
    "halfeven",
    "halfdown",
    "half-up",
    "half-even",
    "half-down",
    "ceil",
    "flooring",
    "Up",
    "Down",
];

validRoundingMode.forEach(function(roundingMode) {
  let nf = new Intl.NumberFormat(undefined, {roundingMode});
  assertEquals(roundingMode, nf.resolvedOptions().roundingMode);
});

invalidRoundingMode.forEach(function(roundingMode) {
  assertThrows(() => {
    let nf = new Intl.NumberFormat(undefined, {roundingMode}); });
});

// Check default is "halfUp"
assertEquals("halfUp", (new Intl.NumberFormat().resolvedOptions().roundingMode));
assertEquals("halfUp", (new Intl.NumberFormat(
    undefined, {roundingMode: undefined}).resolvedOptions().roundingMode));

// Check roundingMode is read once after reading signDisplay

let read = [];
let options = {
  get signDisplay() { read.push('signDisplay'); return undefined; },
  get roundingMode() { read.push('roundingMode'); return undefined; },
};

assertDoesNotThrow(() => new Intl.NumberFormat(undefined, options));
assertEquals("signDisplay,roundingMode", read.join(","));

// Check the rounding behavior.
// Based on http://userguide.icu-project.org/formatparse/numbers/rounding-modes
let inputs =
      [-1.5, -0.9, -0.6, -0.5, -0.4, -0.1, 0.0, 0.1, 0.4, 0.5, 0.6, 0.9, 1.5];
let expectations = {
  "ceiling":
      ["-1", "-0", "-0", "-0", "-0", "-0", "0", "1", "1", "1", "1", "1", "2"],
  "floor":
      ["-2", "-1", "-1", "-1", "-1", "-1", "0", "0", "0", "0", "0", "0", "1"],
  "down":
      ["-1", "-0", "-0", "-0", "-0", "-0", "0", "0", "0", "0", "0", "0", "1"],
  "up":
      ["-2", "-1", "-1", "-1", "-1", "-1", "0", "1", "1", "1", "1", "1", "2"],
  "halfEven":
      ["-2", "-1", "-1", "-0", "-0", "-0", "0", "0", "0", "0", "1", "1", "2"],
  "halfDown":
      ["-1", "-1", "-1", "-0", "-0", "-0", "0", "0", "0", "0", "1", "1", "1"],
  "halfUp":
      ["-2", "-1", "-1", "-1", "-0", "-0", "0", "0", "0", "1", "1", "1", "2"],
};
Object.keys(expectations).forEach(function(roundingMode) {
  let exp = expectations[roundingMode];
  let idx = 0;
  let nf = new Intl.NumberFormat("en", {roundingMode, maximumFractionDigits: 0});
  assertEquals(roundingMode, nf.resolvedOptions().roundingMode);
  inputs.forEach(function(input) {
    let msg = "input: " + input + " with roundingMode: " + roundingMode;
    assertEquals(exp[idx++], nf.format(input), msg);
  })
});
