// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-numberformat-unified
//
// Test the handling of "percent" w/ "unit"

let nf1 = new Intl.NumberFormat("en-US", {
  style: "percent",
  unitDisplay: "long"  // Read, but ignored.
});

let resolved1 = nf1.resolvedOptions();
assertEquals("percent", resolved1.style);
assertEquals(undefined, resolved1.unit);
assertEquals(undefined, resolved1.unitDisplay);

let nf2 = new Intl.NumberFormat("en-US", {
  style: "unit",
  unit: "percent",
  unitDisplay: "long"  // This is OK
});

let resolved2 = nf2.resolvedOptions();
assertEquals("unit", resolved2.style);
assertEquals("percent", resolved2.unit);
assertEquals("long", resolved2.unitDisplay);

let parts = nf2.formatToParts(100);
assertEquals(3, parts.length);
assertEquals("integer", parts[0].type);
assertEquals("100", parts[0].value);
assertEquals("literal", parts[1].type);
assertEquals(" ", parts[1].value);
assertEquals("unit", parts[2].type);
assertEquals("percent", parts[2].value);

let nf3 = new Intl.NumberFormat("en-US", {
  style: "unit",
  unit: "percent"
});

let resolved3 = nf3.resolvedOptions();
assertEquals("unit", resolved3.style);
assertEquals("percent", resolved3.unit);
assertEquals("short", resolved3.unitDisplay);
