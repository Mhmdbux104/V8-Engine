// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal


function assertPlainDate(time, year, month, day) {
  let fields = time.getISOFields();
  let keys = Object.keys(fields);
  assertEquals(4, keys.length);
  assertEquals("calendar", keys[0]);
  assertEquals("isoDay", keys[1]);
  assertEquals("isoMonth", keys[2]);
  assertEquals("isoYear", keys[3]);
  assertEquals(year, fields.isoYear, "isoYear");
  assertEquals(month, fields.isoMonth, "isoMonth");
  assertEquals(day, fields.isoDay, "isoDay");
}

// Simple add
let d = new Temporal.PlainDate(2021, 7, 20);
assertPlainDate(d.add("P1D"), 2021, 7, 21);
assertPlainDate(d.subtract("-P1D"), 2021, 7, 21);
assertPlainDate(d.add("-P1D"), 2021, 7, 19);
assertPlainDate(d.subtract("P1D"), 2021, 7, 19);
assertPlainDate(d.add("P11D"), 2021, 7, 31);
assertPlainDate(d.subtract("-P11D"), 2021, 7, 31);
assertPlainDate(d.add("P12D"), 2021, 8, 1);
assertPlainDate(d.subtract("-P12D"), 2021, 8, 1);

let goodDate = new Temporal.PlainDate(2021, 7, 20);
let badDate = {add: goodDate.add};
assertThrows(() => badDateTime.add("P1D"), TypeError,
    "Method Temporal.PlainDate.prototype.add called on incompatible receiver #<Object>");

// Throw in ToLimitedTemporalDuration
assertThrows(() => (new Temporal.PlainDate(2021, 7, 20)).add("bad duration"), RangeError,
    "Invalid time value");
