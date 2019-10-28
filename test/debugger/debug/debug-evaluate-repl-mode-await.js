// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

Debug = debug.Debug

const evaluate = Debug.evaluateGlobalREPL;

(async () => {
    let result = await evaluate('let promise_result = await Promise.resolve(42);');
    assertEquals(42, result);
    assertEquals(42, promise_result);
})();
