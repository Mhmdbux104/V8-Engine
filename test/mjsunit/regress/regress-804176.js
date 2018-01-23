// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const a = [1];
let callCount = 0;
a[Symbol.iterator] = () => { callCount++; };
assertThrows(() => new Set(a), TypeError);
assertEquals(1, callCount);
