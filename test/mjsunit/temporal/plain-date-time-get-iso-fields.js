// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal


function assertPlainDateTime(datetime, year, month, day, hour, minute, second,
    millisecond, microsecond, nanosecond) {
  let fields = datetime.getISOFields();
  let keys = Object.keys(fields);
  assertEquals(10, keys.length);
  assertEquals("calendar", keys[0]);
  assertEquals("isoDay", keys[1]);
  assertEquals("isoHour", keys[2]);
  assertEquals("isoMicrosecond", keys[3]);
  assertEquals("isoMillisecond", keys[4]);
  assertEquals("isoMinute", keys[5]);
  assertEquals("isoMonth", keys[6]);
  assertEquals("isoNanosecond", keys[7]);
  assertEquals("isoSecond", keys[8]);
  assertEquals("isoYear", keys[9]);
  assertEquals(year, fields.isoYear, datetime);
  assertEquals(month, fields.isoMonth, datetime);
  assertEquals(day, fields.isoDay, datetime);
  assertEquals(hour, fields.isoHour, datetime);
  assertEquals(minute, fields.isoMinute, datetime);
  assertEquals(second, fields.isoSecond, datetime);
  assertEquals(millisecond, fields.isoMillisecond, datetime);
  assertEquals(microsecond, fields.isoMicrosecond, datetime);
  assertEquals(nanosecond, fields.isoNanosecond, datetime);
  assertEquals(datetime.calendar, fields.calendar, datetime);
}

assertPlainDateTime(new Temporal.PlainDateTime(1, 2, 3, 4, 5, 6, 7, 8, 9),
    1, 2, 3, 4, 5, 6, 7, 8, 9);

assertPlainDateTime(new Temporal.PlainDateTime(1, 2, 3, 4, 5, 6, 7, 8),
    1, 2, 3, 4, 5, 6, 7, 8, 0);

assertPlainDateTime(new Temporal.PlainDateTime(1, 2, 3, 4, 5, 6, 7),
    1, 2, 3, 4, 5, 6, 7, 0, 0);

assertPlainDateTime(new Temporal.PlainDateTime(1, 2, 3, 4, 5, 6),
    1, 2, 3, 4, 5, 6, 0, 0, 0);

assertPlainDateTime(new Temporal.PlainDateTime(1, 2, 3, 4, 5),
    1, 2, 3, 4, 5, 0, 0, 0, 0);

assertPlainDateTime(new Temporal.PlainDateTime(1, 2, 3, 4),
    1, 2, 3, 4, 0, 0, 0, 0, 0);

assertPlainDateTime(new Temporal.PlainDateTime(1, 2, 3),
    1, 2, 3, 0, 0, 0, 0, 0, 0);

assertThrows(() => new Temporal.PlainDateTime(1, 2), RangeError,
    "Invalid time value");

assertThrows(() => new Temporal.PlainDateTime(1), RangeError,
    "Invalid time value");

assertThrows(() => new Temporal.PlainDateTime(), RangeError,
    "Invalid time value");

// smallest  values
assertPlainDateTime(new Temporal.PlainDateTime(-25406, 1, 1),
    -25406, 1, 1, 0, 0, 0, 0, 0, 0);

// largest  values
assertPlainDateTime(
    new Temporal.PlainDateTime(29345, 12, 31, 23, 59, 59, 999, 999, 999),
    29345, 12, 31, 23, 59, 59, 999, 999, 999);

assertPlainDateTime(
    new Temporal.PlainDateTime(false, true, true, NaN, undefined, true),
    0, 1, 1, 0, 0, 1, 0, 0, 0, 0);

assertPlainDateTime(
    new Temporal.PlainDateTime(11.9, 12.8, 13.7, 14.6, 15.5, 16.6, 17.7, 18.8, 1.999999),
    11, 12, 13, 14, 15, 16, 17, 18, 1);
