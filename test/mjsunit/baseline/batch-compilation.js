// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --sparkplug --no-always-sparkplug --sparkplug-filter="-"
// Flags: --allow-natives-syntax
// Flags: --baseline-batch-compilation --baseline-batch-compilation-threshold=200

// Bytecode length 24 -> estimated instruction size 120 - 168.
function test1 (a,b) {
  return (a + b + 11) * 42 / a % b;
}

// Bytecode length 24 -> estimated instruction size 120 - 168.
function test2 (a,b) {
  return (a + b + 11) * 42 / a % b;
}

// Trigger bytecode budget interrupt for test1.
for (let i=1; i<1000; ++i) {
  test1(i,4711);
}
// Shouldn't be compiled because of batch compilation.
assertFalse(isBaseline(test1));

// Trigger bytecode budget interrupt for test2.
for (let i=1; i<1000; ++i) {
  test2(i,4711);
}

// Both functions should be compiled with baseline now.
assertTrue(isBaseline(test1));
assertTrue(isBaseline(test2));
