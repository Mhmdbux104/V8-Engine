// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(function frozen() {
  const ary = [1.1]
  Object.defineProperty(ary, 0, {get:run_it} );

  run_it(undefined);

  function run_it(el) {
    try {
      // v8::internal::Runtime_ArrayIncludes_Slow.
      const ret_bool = ary.includes();
      const obj_1 = Object.freeze(ary);
    } catch(err) { // trigger the catch after a RangeError
      ary.length = new Proxy([], function() {});
    }
    ary[0] = 1.1;
    return 2.2;
  }
})();

(function seal() {
  const ary = [1.1]
  Object.defineProperty(ary, 0, {get:run_it} );

  run_it(undefined);

  function run_it(el) {
    try {
      // v8::internal::Runtime_ArrayIncludes_Slow.
      const ret_bool = ary.includes();
      const obj_1 = Object.seal(ary);
    } catch(err) { // trigger the catch after a RangeError
      ary.length = new Proxy([], function() {});
    }
    ary[0] = 1.1;
    return 2.2;
  }
})();

(function preventExtension() {
  const ary = [1.1]
  Object.defineProperty(ary, 0, {get:run_it} );

  run_it(undefined);

  function run_it(el) {
    try {
      // v8::internal::Runtime_ArrayIncludes_Slow.
      const ret_bool = ary.includes();
      const obj_1 = Object.preventExtensions(ary);
    } catch(err) { // trigger the catch after a RangeError
      ary.length = new Proxy([], function() {});
    }
    ary[0] = 1.1;
    return 2.2;
  }
})();
