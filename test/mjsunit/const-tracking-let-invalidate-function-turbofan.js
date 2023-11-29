// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax
// Flags: --turbofan --no-always-turbofan

let a = 1;
// FIXME: add a test where this is undefined before the first write
// FIXME: can it even happen that we optimize write already then?

function foo() {
  return a;
}

function write(newA) {
  a = newA;
}
%PrepareFunctionForOptimization(write);

// Write the same value. This won't invalidate the constness.
write(1);

%OptimizeFunctionOnNextCall(write);
write(1);

%PrepareFunctionForOptimization(foo);
assertEquals(1, foo());

%OptimizeFunctionOnNextCall(foo);
assertEquals(1, foo());
assertOptimized(foo);

print("this should deopt");
write(2);
print("that should've deopted");

assertUnoptimized(foo);
assertEquals(2, foo());
