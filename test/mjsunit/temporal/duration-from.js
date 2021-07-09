// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal

function assertDuration(duration, years, months, weeks, days, hours,
    minutes, seconds, milliseconds, microseconds, nanoseconds, sign, blank) {
  assertEquals(years, duration.years, duration);
  assertEquals(months, duration.months, duration);
  assertEquals(weeks, duration.weeks, duration);
  assertEquals(days, duration.days, duration);
  assertEquals(hours, duration.hours, duration);
  assertEquals(minutes, duration.minutes, duration);
  assertEquals(seconds, duration.seconds, duration);
  assertEquals(milliseconds, duration.milliseconds, duration);
  assertEquals(microseconds, duration.microseconds, duration);
  assertEquals(nanoseconds, duration.nanoseconds, duration);
  assertEquals(sign, duration.sign, duration);
  assertEquals(blank, duration.blank, duration);
}
let d1 = new Temporal.Duration(1, 2, 3, 4, 5, 6, 7, 8, 9, 10);
assertDuration(d1, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 1, false);
let d2 = Temporal.Duration.from(d1);
assertDuration(d2, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 1, false);
assertNotSame(d1, d2);
