// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-struct --allow-natives-syntax

function Foo() {}

function TestInstanceOf() {
  assertThrows(() => Foo instanceof Atomics.Mutex, TypeError);
  assertThrows(() => Foo instanceof Atomics.Condition, TypeError);
  assertThrows(() => Foo instanceof SharedArray, TypeError);
  assertThrows(() => Foo instanceof (new SharedStructType(["foo"])), TypeError);
}

%PrepareFunctionForOptimization(TestInstanceOf);

for (let i = 0; i < 10; i++) TestInstanceOf();

%OptimizeFunctionOnNextCall(TestInstanceOf);

TestInstanceOf();
