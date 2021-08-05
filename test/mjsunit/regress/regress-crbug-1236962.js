// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --budget-for-feedback-vector-allocation=0 --interrupt-budget=1000

var object = {};
(function () {
  Empty = function Empty() { };

  var FuncImpl = new Function();
  var Func = function () {
    if (FuncImpl === undefined) {
      try {
        FuncImpl = new Function();
      } catch (e) {
        throw new Error("");
      }
    }
    return FuncImpl();
  };
  OtherFunc = function OtherFunc(unused = true) {
    var opt_status = Func();
    Empty((opt_status & object.a & object.a & object.a & object.a) !== 0, "");
    Empty((opt_status & object.a) !== 0, "");
  };
  Empty.prepareStackTrace = function () {
    for (let i = 0; i < stack.length; i++) {
      ArrayPrototypePush.call();
    }
  };
})();

for (let i = 0; i < 40; i++) {
  OtherFunc();
}
