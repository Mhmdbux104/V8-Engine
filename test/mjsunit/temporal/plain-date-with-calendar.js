// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal

let d1 = new Temporal.PlainDate(1911, 10, 10);
let badDate = { withCalendar: d1.withCalendar }
assertThrows(() => badDate.withCalendar("iso8601"), TypeError,
    "Method Temporal.PlainDate.prototype.withCalendar called on incompatible receiver #<Object>");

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

let d2 = d1.withCalendar(rocCal);
assertEquals(d2.calendar.id, "roc");
assertPlainDate(d2, 0, 10, 10);

let d3 = d2.withCalendar("iso8601");
assertEquals(d3.calendar.id, "iso8601");
assertPlainDate(d3, 1911, 10, 10);
