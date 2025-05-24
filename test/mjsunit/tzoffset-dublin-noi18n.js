// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --no-icu-timezone-data
// Environment Variables: TZ=Europe/Dublin

// Dublin has negative DST (UTC+00) in winter.
assertEquals(new Date(Date.UTC(2022, 2, 27, 0)),
   new Date(2022, 2, 27, 0));
assertEquals(new Date(Date.UTC(2022, 2, 27, 1)),
   new Date(2022, 2, 27, 2));
assertEquals(new Date(Date.UTC(2022, 2, 27, 2)),
   new Date(2022, 2, 27, 3));
