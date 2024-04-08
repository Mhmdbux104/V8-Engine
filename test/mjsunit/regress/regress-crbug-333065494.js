// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

function __f_47(__v_56, __v_57) {
    var __v_59 = {
      length: __v_57,
      __proto__: __v_56
    };
  try {
    __v_59. __v_59.length;
  } catch (e) {}
}
%PrepareFunctionForOptimization(__f_47);
(function __f_48() {
    __f_47(arguments, 0, []);
})();
(function __f_49() {
    __f_47(arguments, 0, []);
    __f_47(arguments,
    NaN, []);
})();
%OptimizeFunctionOnNextCall(__f_47);
__f_47();
