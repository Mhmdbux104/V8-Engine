// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --const-tracking-let --allow-natives-syntax --maglev
// Flags: --turbofan --no-always-turbofan --no-always-sparkplug

let a = 1;

function read() {
  return a;
}

%PrepareFunctionForOptimization(read);
read();

%OptimizeFunctionOnNextCall(read);
assertEquals(1, read());
assertOptimized(read);

function write(newA) {
  a = newA;
}
%PrepareFunctionForOptimization(write);
write(1);
%OptimizeMaglevOnNextCall(write);

assertOptimized(read);

// Change what `a` is. This is executed in maglev.
write(2);

assertUnoptimized(read);
assertEquals(2, read());
