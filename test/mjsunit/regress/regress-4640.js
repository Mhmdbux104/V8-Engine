// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Some surrounding cases which already worked, for good measure
assertTrue(new Date('275760-10-14') == 'Invalid Date');
assertTrue(new Date('275760-09-23') == 'Invalid Date');
assertTrue(new Date('+275760-09-24') == 'Invalid Date');
assertTrue(new Date('+275760-10-13') == 'Invalid Date');

// The following cases used to throw "illegal access"
assertTrue(new Date('275760-09-24') == 'Invalid Date');
assertTrue(new Date('275760-10-13') == 'Invalid Date');
assertTrue(new Date('+275760-10-13 ') == 'Invalid Date');

// However, dates within the range or valid
assertTrue(new Date('100000-10-13') != 'Invalid Date');
assertTrue(new Date('+100000-10-13') != 'Invalid Date');
assertTrue(new Date('+100000-10-13 ') != 'Invalid Date');

// And also, dates should ignore all of the leading zeros
assertTrue(new Date('0000002021-10-13Z').toUTCString() == 'Wed, 13 Oct 2021 00:00:00 GMT');
// previously outputs 'Wed, 13 Oct 0202 00:00:00 GMT'
assertTrue(new Date('00000002021-10-13Z').toUTCString() == 'Wed, 13 Oct 2021 00:00:00 GMT');
// previously outputs 'Invalid Date'
assertTrue(new Date('000000002021-10-13Z').toUTCString() == 'Wed, 13 Oct 2021 00:00:00 GMT');
// previously outputs 'Sun, 10 Feb 2013 00:00:00 GMT'
assertTrue(new Date('0000000002021-10-13Z').toUTCString() == 'Wed, 13 Oct 2021 00:00:00 GMT');
// previously outputs 'Fri, 13 Oct 2000 00:00:00 GMT'
