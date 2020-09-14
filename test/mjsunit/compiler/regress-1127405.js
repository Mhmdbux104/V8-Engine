// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(function () {
  const __v_5 = Symbol();
  const __v_6 = [{
  }];
  function __f_1(__v_7) {
    try {
      __v_7[__v_5] = __v_7;
    } catch (e) {}
      new  {};
  };
    %PrepareFunctionForOptimization(__f_1);
    for (let __v_8 = 0; __v_8 < __v_6.length; ++__v_8) {
      try {
        __f_1(__v_6[
        __v_8]);
      } catch (e) {}
    };
    %OptimizeFunctionOnNextCall(__f_1);
        __f_1();
})();
