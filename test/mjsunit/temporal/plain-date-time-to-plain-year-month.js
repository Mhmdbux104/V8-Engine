// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal

let d1 = new Temporal.PlainDateTime(2021, 12, 11, 1,2,3,4,5,6);
let badDateTime = { toPlainYearMonth: d1.toPlainYearMonth }
assertThrows(() => badDateTime.toPlainYearMonth(), TypeError,
    "Method Temporal.PlainDateTime.prototype.toPlainYearMonth called on incompatible receiver #<Object>");

function assertPlainYearMonth(ym, year, month) {
  assertEquals(year, ym.year, "year");
  assertEquals(month, ym.month, "month");
}

assertPlainYearMonth(d1.toPlainYearMonth(), 2021, 12);
