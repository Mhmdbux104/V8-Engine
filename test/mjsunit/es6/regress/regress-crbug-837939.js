// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Create a double elements array.
let iterable = new Array(10);
for (let i = 0; i < 10; i++) {
  iterable[i] = 123.123;
}

iterable.length = 0;

// Should not throw here.
new Map(iterable);
