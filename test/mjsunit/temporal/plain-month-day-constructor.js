// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal

function assertPlainMonthDay(monthday, year, month, day) {
  let fields = monthday.getISOFields();
  let keys = Object.keys(fields);
  assertEquals(4, keys.length);
  assertEquals("calendar", keys[0]);
  assertEquals("isoDay", keys[1]);
  assertEquals("isoMonth", keys[2]);
  assertEquals("isoYear", keys[3]);
  assertEquals(year, fields.isoYear, monthday);
  assertEquals(month, fields.isoMonth, monthday);
  assertEquals(day, fields.isoDay, monthday);
  assertEquals(monthday.calendar, fields.calendar, monthday);
}

assertPlainMonthDay(
    new Temporal.PlainMonthDay(10, 10, undefined, 1991),
    1991, 10,  10);
assertPlainMonthDay(
    new Temporal.PlainMonthDay(10, 10),
    1972, 10,  10);
assertPlainMonthDay(
    new Temporal.PlainMonthDay(3, 20, undefined, 2020),
    2020, 3, 20);
assertPlainMonthDay(
    new Temporal.PlainMonthDay(3, 20),
    1972, 3, 20);
assertPlainMonthDay(
    new Temporal.PlainMonthDay(12, 25, undefined, 1),
    1, 12,  25);
assertPlainMonthDay(
    new Temporal.PlainMonthDay(12, 25),
    1972, 12,  25);
assertPlainMonthDay(
    new Temporal.PlainMonthDay(3, 15),
    1972, 3, 15);
assertPlainMonthDay(
    new Temporal.PlainMonthDay(2, 29),
    1972, 2,  29);
assertPlainMonthDay(
    new Temporal.PlainMonthDay(1, 1),
    1972, 1, 1);
assertPlainMonthDay(
    new Temporal.PlainMonthDay(12, 31),
    1972, 12, 31);

assertThrows(() => Temporal.PlainMonthDay(3, 16, undefined, 2021), TypeError,
    "Method invoked on an object that is not Temporal.PlainMonthDay.");
assertThrows(() => Temporal.PlainMonthDay(3, 16), TypeError,
    "Method invoked on an object that is not Temporal.PlainMonthDay.");
assertThrows(() => new Temporal.PlainMonthDay(), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(3), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(3, 0), RangeError,
    "Invalid time value");

assertPlainMonthDay(new Temporal.PlainMonthDay(3, 17), 1972, 3, 17);

// Wrong month
assertThrows(() => new Temporal.PlainMonthDay(13, 7), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(13, 7, undefined, 2021), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(0, 7), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(0, 7, undefined, 2021), RangeError,
    "Invalid time value");

// Wrong day for month
assertThrows(() => new Temporal.PlainMonthDay(1, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(2, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(3, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(4, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(5, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(6, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(7, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(8, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(9, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(10, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(11, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(12, 0), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(1, 32), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(2, 30), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(3, 32), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(4, 31), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(5, 32), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(6, 31), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(7, 32), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(8, 32), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(9, 31), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(10, 32), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(11, 31), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(12, 32), RangeError,
    "Invalid time value");
// Right day for month
assertPlainMonthDay((new Temporal.PlainMonthDay(1, 31)), 1972, 1, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(2, 28)), 1972, 2, 28);
assertPlainMonthDay((new Temporal.PlainMonthDay(3, 31)), 1972, 3, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(4, 30)), 1972, 4, 30);
assertPlainMonthDay((new Temporal.PlainMonthDay(5, 31)), 1972, 5, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(6, 30)), 1972, 6, 30);
assertPlainMonthDay((new Temporal.PlainMonthDay(7, 31)), 1972, 7, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(8, 31)), 1972, 8, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(9, 30)), 1972, 9, 30);
assertPlainMonthDay((new Temporal.PlainMonthDay(10, 31)), 1972, 10, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(11, 30)), 1972, 11, 30);
assertPlainMonthDay((new Temporal.PlainMonthDay(12, 31)), 1972, 12, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(1, 31, undefined, 2021)), 2021, 1, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(2, 28, undefined, 2021)), 2021, 2, 28);
assertPlainMonthDay((new Temporal.PlainMonthDay(3, 31, undefined, 2021)), 2021, 3, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(4, 30, undefined, 2021)), 2021, 4, 30);
assertPlainMonthDay((new Temporal.PlainMonthDay(5, 31, undefined, 2021)), 2021, 5, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(6, 30, undefined, 2021)), 2021, 6, 30);
assertPlainMonthDay((new Temporal.PlainMonthDay(7, 31, undefined, 2021)), 2021, 7, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(8, 31, undefined, 2021)), 2021, 8, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(9, 30, undefined, 2021)), 2021, 9, 30);
assertPlainMonthDay((new Temporal.PlainMonthDay(10, 31, undefined, 2021)), 2021, 10, 31);
assertPlainMonthDay((new Temporal.PlainMonthDay(11, 30, undefined, 2021)), 2021, 11, 30);
assertPlainMonthDay((new Temporal.PlainMonthDay(12, 31, undefined, 2021)), 2021, 12, 31);

// Check Feb 29 for Leap year
assertThrows(() => new Temporal.PlainMonthDay(2, 29, undefined, 1990), RangeError,
    "Invalid time value");
assertPlainMonthDay((new Temporal.PlainMonthDay(2, 29, undefined, 2000)), 2000, 2, 29);

assertThrows(() => new Temporal.PlainMonthDay(2, 29, undefined, 2001), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(2, 29, undefined, 2002), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(2, 29, undefined, 2003), RangeError,
    "Invalid time value");
assertPlainMonthDay((new Temporal.PlainMonthDay(2, 29, undefined, 2004)), 2004, 2, 29);
assertThrows(() => new Temporal.PlainMonthDay(2, 29, undefined, 2100), RangeError,
    "Invalid time value");

// Infinty
assertThrows(() => new Temporal.PlainMonthDay(Infinity, 28), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(-Infinity, 28), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(12, Infinity), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(12, -Infinity), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(Infinity, 28, undefined,  2021), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(-Infinity, 28, undefined, 2021), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(12, Infinity, undefined, 2021), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(12, -Infinity, undefined, 2021), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(3, 12, undefined, Infinity), RangeError,
    "Invalid time value");
assertThrows(() => new Temporal.PlainMonthDay(3, 12, undefined, -Infinity), RangeError,
    "Invalid time value");

// TODO Test calendar
//
