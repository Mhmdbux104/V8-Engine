// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt

/* Test deopt behaviors when the prototype has elements */

// filter
// FAIL!
(function () {
  var array = [,];

  function lt0 (v, k, arr) { return v > 0; }
  function filter() {
    return array.filter(lt0);
  }

  filter(); filter();

  %OptimizeFunctionOnNextCall(filter);
  assertEquals(filter(), []);

  array.__proto__.push(6);
  // deopt
  var narr = filter();
  assertNotEquals(Object.getOwnPropertyDescriptor(narr, 0), undefined);
  assertEquals(narr, [6]);
})();
