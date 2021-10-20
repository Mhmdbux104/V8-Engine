// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const s0 = '2021-10-22Z';

// V8 reads at most kMaxSignificantDigits (9) to build the value of a numeral,
// so let's test up to 9 leading zeros.
for (let i = 1; i < 10; i++) {
  const s1 = '0'.repeat(i) + s0;
  assertTrue(new Date(s0).getTime() == new Date(s1).getTime());
}

// With same input date string,
// Date() and Date.parse() should return the same date
assertTrue(new Date(s0).getTime() == Date.parse(s0));
