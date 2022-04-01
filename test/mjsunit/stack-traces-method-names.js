// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Check that the dynamic type name ('A') is not prepended to the inferred
// method name ('C.a') in error.stack output.
try {
  const A = function() {};
  const C = A;
  C.prototype.a = function() {
    throw new Error;
  };
  (new A).a();
} catch (e) {
  const lines = e.stack.split('\n');
  assertMatches(/^\s+at C\.a \(\S+\)/, lines[1]);
}

// Check that the user configured method name ('SomeClass.someMethod') is used
// as-is in error.stack output without prepending the inferred type name ('A').
try {
  const A = function() {};
  A.prototype.a = function() {
    throw new Error;
  };
  Object.defineProperty(A.prototype.a, 'name', {value: 'SomeClass.someMethod'});
  (new A).a();
} catch (e) {
  const lines = e.stack.split('\n');
  assertMatches(/^\s+at SomeClass\.someMethod \[as a\] \(\S+\)/, lines[1]);
}
