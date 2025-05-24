// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-icu-timezone-data
// Environment Variables: TZ=Europe/Dublin

// 2017-03-26T01:00 : UTC => UTC+1
assertEquals(new Date(Date.UTC(2017, 2, 26, 0, 59)),
   new Date(2017, 2, 26, 0, 59));
assertEquals(new Date(Date.UTC(2017, 2, 26, 1)),
   new Date(2017, 2, 26, 1));
assertEquals(new Date(Date.UTC(2017, 2, 26, 1, 30)),
   new Date(2017, 2, 26, 1, 30));
assertEquals(new Date(Date.UTC(2017, 2, 26, 1)),
   new Date(2017, 2, 26, 2));
assertEquals(new Date(Date.UTC(2017, 2, 26, 1, 30)),
   new Date(2017, 2, 26, 2, 30));
assertEquals((new Date(2017, 2, 26, 2, 30)).getTimezoneOffset(),
   (new Date(2017, 2, 26, 1, 30)).getTimezoneOffset());

// 2017-10-29T02:00 : UTC+1 => UTC
assertEquals(new Date(Date.UTC(2017, 9, 28, 23, 59)),
   new Date(2017, 9, 29, 0, 59));
assertEquals(new Date(Date.UTC(2017, 9, 29, 0)),
   new Date(2017, 9, 29, 1));
assertEquals(new Date(Date.UTC(2017, 9, 29, 0, 30)),
   new Date(2017, 9, 29, 1, 30));
assertEquals(new Date(Date.UTC(2017, 9, 29, 0, 59)),
   new Date(2017, 9, 29, 1, 59));
assertEquals(new Date(Date.UTC(2017, 9, 29, 2)),
   new Date(2017, 9, 29, 2));
assertEquals(new Date(Date.UTC(2017, 9, 29, 3)),
   new Date(2017, 9, 29, 3));
