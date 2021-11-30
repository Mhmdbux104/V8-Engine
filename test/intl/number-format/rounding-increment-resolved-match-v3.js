// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-number-format-v3

let validRoundingIncrements = [
  1, 5, 10, 50, 100, 500, 1000, 5000, 10000, 50000, 100000, 500000, 1000000,
  5000000 ];

validRoundingIncrements.forEach(function(roundingIncrement) {
  let nf = new Intl.NumberFormat(undefined, {roundingIncrement});
  assertEquals(roundingIncrement, nf.resolvedOptions().roundingIncrement);
});
