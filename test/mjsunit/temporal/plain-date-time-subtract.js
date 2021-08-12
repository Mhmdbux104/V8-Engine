// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal


function assertPlainDateTime(time, year, month, day, hour, minute, second, millisecond, microsecond, nanosecond) {
  let fields = time.getISOFields();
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
  assertEquals(year, fields.isoYear, "isoYear");
  assertEquals(month, fields.isoMonth, "isoMonth");
  assertEquals(day, fields.isoDay, "isoDay");
  assertEquals(hour, fields.isoHour, "isoHour");
  assertEquals(minute, fields.isoMinute, "isoMinute");
  assertEquals(second, fields.isoSecond, "isoSecond");
  assertEquals(millisecond, fields.isoMillisecond, "isoMillisecond");
  assertEquals(microsecond, fields.isoMicrosecond, "isoMicrosecond");
  assertEquals(nanosecond, fields.isoNanosecond, "isoNanosecond");
  assertEquals(time.calendar, fields.calendar, "calendar");
}

// Simple subtract
assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("-PT9H8M7.080090010S"), 2021, 7, 20, 10, 10, 10, 84, 95, 16);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 0,0,0,0,1,996))
    .subtract("-PT0.0000071S"), 2021, 7, 20, 0, 0, 0, 0, 9, 96);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 0,0,0,1,996))
    .subtract("-PT0.0071S"), 2021, 7, 20, 0, 0, 0, 9, 96, 0);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 0,0,1,996))
    .subtract("-PT7.1S"), 2021, 7, 20, 0, 0, 9, 96, 0, 0, 0);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 0,1,59))
    .subtract("-PT5M7S"), 2021, 7, 20, 0, 7, 6, 0, 0, 0);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,59))
    .subtract("-PT5H7M"), 2021, 7, 20, 7, 6, 0, 0, 0, 0);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 19))
    .subtract("-PT8H"),  2021, 7, 21, 3, 0, 0, 0, 0, 0);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 21,52,53,994,995,996))
    .subtract("-PT5H13M11.404303202S"), 2021, 7, 21, 3, 6, 5, 399, 299, 198);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 0,0,0,0,0,995))
    .subtract("-PT0.000000006S"), 2021, 7, 20, 0, 0, 0, 0, 1, 1);
assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 0,0,0,0,0,995))
    .subtract("-PT0.00000006S"), 2021, 7, 20, 0, 0, 0, 0, 1, 55);
assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 0,0,0,0,0,995))
    .subtract("-PT0.0000006S"), 2021, 7, 20, 0, 0, 0, 0, 1, 595);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("PT0.000000007S"), 2021, 7, 20, 1, 2, 3, 4, 4, 999);
assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("PT0.000005007S"), 2021, 7, 20, 1, 2, 3, 3, 999, 999);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("PT0.004005007S"), 2021, 7, 20, 1, 2, 2, 999, 999, 999);
assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("PT0.005006007S"), 2021, 7, 20, 1, 2, 2, 998, 998, 999);
assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("PT4.005006007S"), 2021, 7, 20, 1, 1, 58, 998, 998, 999);

assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("PT4S"), 2021, 7, 20, 1, 1, 59, 4, 5, 6);
assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("PT5M"), 2021, 7, 20, 0, 57, 3, 4, 5, 6);
assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("PT1H5M"), 2021, 7, 19, 23, 57, 3, 4, 5, 6);
assertPlainDateTime((new Temporal.PlainDateTime(2021, 7, 20, 1,2,3,4,5,6))
    .subtract("PT1H5M4S"), 2021, 7, 19, 23, 56, 59, 4, 5, 6);

let goodDateTime = new Temporal.PlainDateTime(2021, 7, 20, 1,2,3);
let badDateTime = {subtract: goodDateTime.subtract};
assertThrows(() => badDateTime.subtract("PT30M"), TypeError,
    "Method Temporal.PlainDateTime.prototype.subtract called on incompatible receiver #<Object>");

// Throw in ToLimitedTemporalDuration
assertThrows(() => (new Temporal.PlainDateTime(2021, 7, 20, 1,2,3)).subtract("bad duration"), RangeError,
    "Invalid time value");
