// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let df = new Intl.DateTimeFormat("en", {
  weekday: "narrow",
  era: "narrow",
  year: "2-digit",
  month: "2-digit",
  day: "2-digit",
  hour: "2-digit",
  minute: "2-digit",
  second: "2-digit",
  fractionalSecondDigit: 2,
  timeZoneName: "short"});
let resolvedOptionsKeys = Object.keys(df.resolvedOptions()).join(":");

assertEquals(
    "locale:calendar:numberingSystem:timeZone:hourCycle:hour12:weekday:era:" +
    "year:month:day:hour:minute:second:timeZoneName",
    resolvedOptionsKeys);
