// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --harmony-temporal

// Test with Date

const year_in_sec = 24*60*60*365;
const number_of_random_test = 500;
for (i = 0; i < number_of_random_test ; i++) {
  // bertween -5000 years and +5000 years
  let ms = Math.floor(Math.random() * year_in_sec * 1000 * 10000) - year_in_sec * 1000 * 5000;
  // Temporal auto precision will remove trailing zeros in milliseconds so we only
  // compare the first 19 char- to second.
  let d = new Date(ms)
  dateout = d.toJSON().substr(0,19);
  temporalout = Temporal.Instant.fromEpochMilliseconds(ms).toJSON().substr(0, 19);
  if (dateout[0] != '0') {
    assertEquals(dateout, temporalout, ms);
  }
}
