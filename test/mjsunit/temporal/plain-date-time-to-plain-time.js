// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal

let d1 = new Temporal.PlainDateTime(2021, 12, 11, 1,2,3,4,5,6);
let badDateTime = { toPlainTime: d1.toPlainTime }
assertThrows(() => badDateTime.toPlainTime(), TypeError,
    "Method Temporal.PlainDateTime.prototype.toPlainTime called on incompatible receiver #<Object>");

function assertPlainTime(time, hour, minute, second, millisecond, microsecond, nanosecond) {
  assertEquals(hour, time.hour, "hour");
  assertEquals(minute, time.minute, "minute");
  assertEquals(second, time.second, "second");
  assertEquals(millisecond, time.millisecond, "millisecond");
  assertEquals(microsecond, time.microsecond, "microsecond");
  assertEquals(nanosecond, time.nanosecond, "nanosecond");
}

assertPlainTime(d1.toPlainTime(), 1, 2, 3, 4, 5, 6);
