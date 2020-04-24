// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --harmony-promise-any

var asyncAssertsExpected = 0;

function assertAsyncRan() { ++asyncAssertsExpected; }

function assertAsync(b, s) {
  if (b) {
    print(s, "succeeded");
  } else {
    %AbortJS(s + " FAILED!");  // Simply throwing here will have no effect.
  }
  --asyncAssertsExpected;
}

function assertAsyncDone(iteration) {
  var iteration = iteration || 0;
  %EnqueueMicrotask(function() {
    if (asyncAssertsExpected === 0)
      assertAsync(true, "all")
    else if (iteration > 10)  // Shouldn't take more.
      assertAsync(false, "all... " + asyncAssertsExpected)
    else
      assertAsyncDone(iteration + 1)
  });
}

(function() {
  Promise.any([]).then(
    assertUnreachable,
    function(x) {
      assertAsync(x.errors.length === 0, "any/rejected"); }
  );
  assertAsyncRan();
})();

(function() {
  var p1 = Promise.resolve(1);
  var p2 = Promise.resolve(2);
  var p3 = Promise.resolve(3);
  Promise.any([p1, p2, p3]).then(
    function(x) { assertAsync(x === 1, "any/resolved/one"); },
    assertUnreachable
  );
  assertAsyncRan();
})();

(function() {
  var p1 = Promise.reject(1);
  var p2 = Promise.resolve(2);
  var p3 = Promise.resolve(3);
  Promise.any([p1, p2, p3]).then(
    function(x) { assertAsync(x === 2, "any/resolved/two"); },
    assertUnreachable
  );
  assertAsyncRan();
})();

(function() {
  var p1 = Promise.reject(1);
  var p2 = Promise.reject(2);
  var p3 = Promise.reject(3);
  Promise.any([p1, p2, p3]).then(
    assertUnreachable,
    function(x) {
      assertAsync(x.errors.length === 3, "any/reject");
      assertAsync(x.errors[0] === 1, "any/reject/0");
      assertAsync(x.errors[1] === 2, "any/reject/1");
      assertAsync(x.errors[2] === 3, "any/reject/2");
    }
  );
  assertAsyncRan();
  assertAsyncRan();
  assertAsyncRan();
  assertAsyncRan();
})();

(async function() {
  var p1 = Promise.reject(1);
  var p2 = Promise.reject(2);
  var p3 = Promise.reject(3);
  try {
    await Promise.any([p1, p2, p3]);
  } catch (error) {
    assertAsync(true, "all/rejected");
  }
  assertAsyncRan();
})();

assertAsyncDone();
