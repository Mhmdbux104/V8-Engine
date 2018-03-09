// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-array-smoosh

assertEquals(Array.prototype.smooshMap.length, 1);
assertEquals(Array.prototype.smooshMap.name, 'smooshMap');

assertEquals(
  [1, 2, 3, 4].smooshMap((element) => [element, element ** 2]),
  [1, 1, 2, 4, 3, 9, 4, 16]
);
assertEquals(
  [1, 2, 3, 4].smooshMap((element) => [[element, element ** 2]]),
  [[1, 1], [2, 4], [3, 9], [4, 16]]
);
