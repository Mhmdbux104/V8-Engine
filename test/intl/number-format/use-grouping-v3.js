// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-number-format-v3

let validUseGrouping = [
    "min2",
    "auto",
    "always",
    false,
];

let invalidUseGrouping = [
    "min-2",
    "true",
];

validUseGrouping.forEach(function(useGrouping) {
  let nf = new Intl.NumberFormat(undefined, {useGrouping});
  assertEquals(useGrouping, nf.resolvedOptions().useGrouping);
});

invalidUseGrouping.forEach(function(useGrouping) {
  assertThrows(() => {let nf = new Intl.NumberFormat(undefined, {useGrouping}); });
});

// useGrouping: undefined get "auto"
assertEquals("auto",
    (new Intl.NumberFormat()).resolvedOptions().useGrouping);
assertEquals("auto",
    (new Intl.NumberFormat(undefined, {useGrouping: undefined}))
        .resolvedOptions().useGrouping);

// useGrouping: true get "always"
assertEquals("always",
    (new Intl.NumberFormat(undefined, {useGrouping: true}))
        .resolvedOptions().useGrouping);

// useGrouping: false get false
// useGrouping: "" get false
assertEquals(false,
    (new Intl.NumberFormat(undefined, {useGrouping: false}))
        .resolvedOptions().useGrouping);
assertEquals(false,
    (new Intl.NumberFormat(undefined, {useGrouping: ""}))
        .resolvedOptions().useGrouping);
