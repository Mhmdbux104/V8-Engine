// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turboprop --fuzzing --stress-concurrent-inlining-attach-code
// Flags: --allow-natives-syntax --interrupt-budget=1000

function main() {
  function foo() {
    try { return foo() } catch (_) {}
  }

  %PrepareFunctionForOptimization(foo);
  foo();
  foo();
  %OptimizeFunctionOnNextCall(foo);
  foo();
}

for (let i = 0; i < 150; i++) main();
