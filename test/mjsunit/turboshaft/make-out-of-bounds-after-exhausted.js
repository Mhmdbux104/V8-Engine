// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbofan --allow-natives-syntax


let rab = new ArrayBuffer(3, {maxByteLength: 5});
let ta = new Int8Array(rab, 1);

// Ensure the TypedArray is correctly initialized.
assertEquals(ta.length, 2);
assertEquals(ta.byteOffset, 1);

ta[0] = 11;
ta[1] = 22;

let it = ta.values();
let r;

function target() {
  return it.next()
}

// Fetch the first value.
%PrepareFunctionForOptimization(target);

r = target();
assertEquals(r.done, false);
assertEquals(r.value, 11);

// Fetch the second value.

r = target();
assertEquals(r.done, false);
assertEquals(r.value, 22);

// Iterator is now exhausted.

r = target();
assertEquals(r.done, true);
assertEquals(r.value, undefined);

// Resize buffer to zero.
rab.resize(0);

// TypedArray is now out-of-bounds.
assertEquals(ta.length, 0);
assertEquals(ta.byteOffset, 0);

// Calling next doesn't throw an error.
%OptimizeFunctionOnNextCall(target);
r = target();
assertEquals(r.done, true);
assertEquals(r.value, undefined);

// Resize buffer so the typed array is again in-bounds.
rab.resize(5);

// Attempt to fetch another value from an already exhausted iterator.
%OptimizeFunctionOnNextCall(target);
r = target();
assertEquals(r.done, true);
assertEquals(r.value, undefined);

assertOptimized(target);
