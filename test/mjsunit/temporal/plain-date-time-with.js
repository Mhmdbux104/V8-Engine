// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal

let d1 = new Temporal.PlainDateTime(1911, 11, 10, 4, 5, 6, 7, 8, 9);
let badDate = { with: d1.with }
assertThrows(() => badDate.with(), TypeError,
    "Method Temporal.PlainDateTime.prototype.with called on incompatible receiver #<Object>");

let invalidArgument = "invalid_argument";
assertThrows(() => d1.with(null), TypeError, invalidArgument);
assertThrows(() => d1.with(undefined), TypeError, invalidArgument);
assertThrows(() => d1.with("string is invalid"), TypeError, invalidArgument);
assertThrows(() => d1.with(true), TypeError, invalidArgument);
assertThrows(() => d1.with(false), TypeError, invalidArgument);
assertThrows(() => d1.with(NaN), TypeError, invalidArgument);
assertThrows(() => d1.with(Infinity), TypeError, invalidArgument);
assertThrows(() => d1.with(123), TypeError, invalidArgument);
assertThrows(() => d1.with(456n), TypeError, invalidArgument);
assertThrows(() => d1.with(Symbol()), TypeError, invalidArgument);
let date = Temporal.Now.plainDateISO();
assertThrows(() => d1.with(date), TypeError, invalidArgument);
let dateTime = Temporal.Now.plainDateTimeISO();
assertThrows(() => d1.with(dateTime), TypeError, invalidArgument);
let time = Temporal.Now.plainTimeISO();
assertThrows(() => d1.with(time), TypeError, invalidArgument);
let ym = new Temporal.PlainYearMonth(2021, 7);
assertThrows(() => d1.with(ym), TypeError, invalidArgument);
let md = new Temporal.PlainMonthDay(12, 25);
assertThrows(() => d1.with(md), TypeError, invalidArgument);
assertThrows(() => d1.with({calendar: "iso8601"}), TypeError, invalidArgument);
assertThrows(() => d1.with({timeZone: "UTC"}), TypeError, invalidArgument);
// options is not undefined or object
assertThrows(() => d1.with({day: 3}, null), TypeError, invalidArgument);
assertThrows(() => d1.with({day: 3}, "string is invalid"), TypeError, invalidArgument);
assertThrows(() => d1.with({day: 3}, true), TypeError, invalidArgument);
assertThrows(() => d1.with({day: 3}, false), TypeError, invalidArgument);
assertThrows(() => d1.with({day: 3}, 123), TypeError, invalidArgument);
assertThrows(() => d1.with({day: 3}, 456n), TypeError, invalidArgument);
assertThrows(() => d1.with({day: 3}, Symbol()), TypeError, invalidArgument);
assertThrows(() => d1.with({day: 3}, NaN), TypeError, invalidArgument);
assertThrows(() => d1.with({day: 3}, Infinity), TypeError, invalidArgument);

function assertPlainDateTime(dateTime, year, month, day,
    hour, minute, second, millisecond, microsecond, nanosecond) {
  assertEquals(year, dateTime.year, "year");
  assertEquals(month, dateTime.month, "month");
  assertEquals(day, dateTime.day, "day");
  assertEquals(hour, dateTime.hour, "hour");
  assertEquals(minute, dateTime.minute, "minute");
  assertEquals(second, dateTime.second, "second");
  assertEquals(millisecond, dateTime.millisecond, "millisecond");
  assertEquals(microsecond, dateTime.microsecond, "microsecond");
  assertEquals(nanosecond, dateTime.nanosecond, "nanosecond");
  assertEquals(dateTime.calendar, dateTime.calendar, "calendar");
}

assertPlainDateTime(d1.with({year: 2021}), 2021, 11, 10, 4, 5, 6, 7, 8, 9);
assertPlainDateTime(d1.with({month: 3}), 1911, 3, 10, 4, 5, 6, 7, 8, 9);
assertPlainDateTime(d1.with({monthCode: "M05"}), 1911, 5, 10, 4, 5, 6, 7, 8, 9);
assertPlainDateTime(d1.with({day: 1}), 1911, 11, 1, 4, 5, 6, 7, 8, 9);
assertPlainDateTime(d1.with({hour: 2}), 1911, 11, 10, 2, 5, 6, 7, 8, 9);
assertPlainDateTime(d1.with({minute: 3}), 1911, 11, 10, 4, 3, 6, 7, 8, 9);
assertPlainDateTime(d1.with({second: 4}), 1911, 11, 10, 4, 5, 4, 7, 8, 9);
assertPlainDateTime(d1.with({millisecond: 5}), 1911, 11, 10, 4, 5, 6, 5, 8, 9);
assertPlainDateTime(d1.with({microsecond: 6}), 1911, 11, 10, 4, 5, 6, 7, 6, 9);
assertPlainDateTime(d1.with({nanosecond: 7}), 1911, 11, 10, 4, 5, 6, 7, 8, 7);

// A simplified version of Republic of China calendar
let rocCal = {
  iso8601: new Temporal.Calendar("iso8601"),
  get id() {return "roc";},
  dateFromFields: function(fields, options) {
    fields.year -= 1911;
    return this.iso8601.dateFromFields(fields, options);
  },
  year: function(date) { return this.iso8601.year(date) - 1911; },
  month: function(date) { return this.iso8601.month(date); },
  monthCode: function(date) { return this.iso8601.monthCode(date); },
  day: function(date) { return this.iso8601.day(date); },
};
