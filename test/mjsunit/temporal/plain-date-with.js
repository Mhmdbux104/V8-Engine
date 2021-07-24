// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal


function assertPlainDate(date, year, month, day) {
  let fields = date.getISOFields();
  let keys = Object.keys(fields);
  assertEquals(4, keys.length);
  assertEquals("calendar", keys[0]);
  assertEquals("isoDay", keys[1]);
  assertEquals("isoMonth", keys[2]);
  assertEquals("isoYear", keys[3]);
  assertEquals(year, date.year, "year");
  assertEquals(month, date.month, "month");
  assertEquals(day, date.day, "day");
  assertEquals(date.calendar, date.calendar, "calendar");
}

let d1 = new Temporal.PlainDate(1911, 10, 10);

assertPlainDate(d1.with({year:2021}), 2021, 10, 10);
assertPlainDate(d1.with({month:11}), 1911, 11, 10);
assertPlainDate(d1.with({monthCode:"M05"}), 1911, 5, 10);
assertPlainDate(d1.with({day:30}), 1911, 10, 30);
assertPlainDate(d1.with({year:2021, hour: 30}), 2021, 10, 10);
assertPlainDate(d1.with({month:11, minute: 71}), 1911, 11, 10);
assertPlainDate(d1.with({monthCode:"M05", second: 90}), 1911, 5, 10);
assertPlainDate(d1.with({day:30, era:"BC" }), 1911, 10, 30);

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

let d2 = new Temporal.PlainDate(2021, 7, 20, rocCal);

assertPlainDate(d2, 110, 7, 20);
assertPlainDate(d2.with({year: 1912}), 1, 7, 20);
assertPlainDate(d2.with({year: 1987}), 76, 7, 20);

assertThrows(() => d1.with(new Temporal.PlainDate(2021, 7, 1)), TypeError,
    "invalid_argument");
assertThrows(() => d1.with(new Temporal.PlainDateTime(2021, 7, 1, 12, 13)), TypeError,
    "invalid_argument");
assertThrows(() => d1.with(new Temporal.PlainTime(1, 12, 13)), TypeError,
    "invalid_argument");
assertThrows(() => d1.with(new Temporal.PlainYearMonth(1991, 12)), TypeError,
    "invalid_argument");
assertThrows(() => d1.with(new Temporal.PlainMonthDay(5, 12)), TypeError,
    "invalid_argument");
assertThrows(() => d1.with("2012-05-13"), TypeError,
    "invalid_argument");
assertThrows(() => d1.with({calendar: "iso8601"}), TypeError,
    "invalid_argument");
assertThrows(() => d1.with({timeZone: "UTC"}), TypeError,
    "invalid_argument");
