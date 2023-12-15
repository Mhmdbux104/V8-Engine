// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax
// Flags: --turbofan --no-always-turbofan

let a = 1;
// FIXME: add a test where this is undefined before the first write
// FIXME: can it even happen that we optimize write already then?

function read() {
  return a;
}

%PrepareFunctionForOptimization(read);
assertEquals(1, read());

%OptimizeFunctionOnNextCall(read);
assertEquals(1, read());
assertOptimized(read);

function write(newA) {
  a = newA;
}
%PrepareFunctionForOptimization(write);

// Write the same value. This won't invalidate the constness.
write(1);
assertOptimized(read);

%OptimizeFunctionOnNextCall(write);
write(1);
assertOptimized(read);

// This deopts `write`, then invalidates the constness which deopts `read`.
write(2);

assertUnoptimized(write);
assertUnoptimized(read);
assertEquals(2, read());
