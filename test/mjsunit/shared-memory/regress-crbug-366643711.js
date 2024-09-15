// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-struct --allow-natives-syntax

(function TestNegativeNotify() {
  const mutex = new Atomics.Mutex;
  const cv = new Atomics.Condition;
  Atomics.Mutex.lockAsync(mutex, async () => {
    await Atomics.Condition.waitAsync(cv, mutex);
  })
  const asyncLoop = () => {
    if (%AtomicsSynchronizationPrimitiveNumWaitersForTesting(cv) === 1) {
      Atomics.Condition.notify(cv, -14);
      return;
    }
    setTimeout(asyncLoop, 0);
  };
  asyncLoop();
})();
