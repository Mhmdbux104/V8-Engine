// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-intl-duration-format

assertEquals(
    "locale,numberingSystem,style,years,yearsDisplay,months,monthsDisplay," +
    "weeks,weeksDisplay,days,daysDisplay,hours,hoursDisplay,minutes," +
    "minutesDisplay,seconds,secondsDisplay,milliseconds,millisecondsDisplay," +
    "microseconds,microsecondsDisplay,nanoseconds,nanosecondsDisplay",
    Object.keys((new Intl.DurationFormat("fr").resolvedOptions())).toString());
assertEquals(
    "locale,numberingSystem,style,years,yearsDisplay,months,monthsDisplay," +
    "weeks,weeksDisplay,days,daysDisplay,hours,hoursDisplay,minutes," +
    "minutesDisplay,seconds,secondsDisplay,milliseconds,millisecondsDisplay," +
    "microseconds,microsecondsDisplay,nanoseconds,nanosecondsDisplay," +
    "fractionalDigits",
    Object.keys((new Intl.DurationFormat("fr",
          {fractionalDigits:3}).resolvedOptions())).toString());
