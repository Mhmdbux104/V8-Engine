// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --async-stack-traces

// Basic test with Promise.allSettled().
(function() {
  async function fine() { }

  async function thrower() {
    await fine();
    throw new Error();
  }

  async function driver() {
    return await Promise.allSettled([fine(), fine(), thrower(), thrower()]);
  }

  async function test(f) {
    const results = await f();
    results.filter(p => p.status === 'rejected').map(p => p.reason).map(e => {
      assertInstanceof(e, Error);
      assertMatches(/Error.+at thrower.+at async Promise.allSettled \(index [0-9]\).+at async driver.+at async test/ms, e.stack);
    });
  }

  assertPromiseResult((async () => {
    %PrepareFunctionForOptimization(thrower);
    %PrepareFunctionForOptimization(driver);
    await test(driver);
    await test(driver);
    %OptimizeFunctionOnNextCall(thrower);
    await test(driver);
    %OptimizeFunctionOnNextCall(driver);
    await test(driver);
  })());
})();
