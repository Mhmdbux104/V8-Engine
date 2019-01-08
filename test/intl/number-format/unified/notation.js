// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-numberformat-unified

const validNotations = [
    "standard",
    "scientific",
    "engineering",
    "compact",
];

for (const notation of validNotations) {
  let resolved = new Intl.NumberFormat("en",
      {notation}).resolvedOptions();
  assertEquals(notation, resolved.notation);
}
