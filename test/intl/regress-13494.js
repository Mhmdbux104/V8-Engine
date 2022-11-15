// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Test the new Date( date.toLocaleString("en-US")) is not invalid.
// This is not guaranteed by the standard but many code use that to set the
// timezone as suggested in
// https://stackoverflow.com/questions/15141762/how-to-initialize-a-javascript-date-to-a-particular-time-zone

let d = new Date();
let invalid = "Invalid Date";
let largestDiff = 25*60*60*1000;
let d1 = new Date(d.toLocaleString("en-US"));
assertFalse(d1 == invalid);
// The milliseconds are different between d1 and d.
assertTrue(Math.abs(d1-d) < 1000);

let d2 = new Date(d.toLocaleString("en-US", {timeZone: "Asia/Taipei"}));
assertFalse(d2 == invalid);
// The differences should be within 25 hours.
assertTrue(Math.abs(d2-d) < largestDiff);

let d3 = new Date(d.toLocaleString("en-US", {timeZone: "Africa/Lusaka"}));
assertFalse(d3 == invalid);
// The differences should be within 25 hours.
assertTrue(Math.abs(d3-d) < largestDiff);
