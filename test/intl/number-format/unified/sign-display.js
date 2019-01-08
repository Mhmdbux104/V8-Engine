// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-numberformat-unified

const testData = [
    ["auto",        "-123",  "0",  "0",  "123"],
    ["always",      "-123",  "-0", "+0", "+123"],
    ["never",       "123",   "0",  "0",  "123"],
    ["except-zero", "-123",  "0",  "0",  "+123"],
];

for (const data of testData) {
  let nf = new Intl.NumberFormat("en", {signDisplay: data[0]});
  assertEquals(nf.resolvedOptions().signDisplay, data[0]);
  assertEquals(nf.format(-123), data[1]);
  // assertEquals(nf.format(-0), data[2]);
  assertEquals(nf.format(0), data[3]);
  assertEquals(nf.format(123), data[4]);
}
