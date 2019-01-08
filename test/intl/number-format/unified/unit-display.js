// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-numberformat-unified

const validUnitDisplay = [
    "short",
    "narrow",
    "long",
];

for (const unitDisplay of validUnitDisplay) {
  let resolved = new Intl.NumberFormat("en",
      {style: 'unit', unit: "meter", unitDisplay}).resolvedOptions();
  assertEquals('unit', resolved.style);
  assertEquals(unitDisplay, resolved.unitDisplay);
}
