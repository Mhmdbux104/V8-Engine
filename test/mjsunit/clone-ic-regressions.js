// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --allow-natives-syntax
function test(a, b) {
  function clone(o) {
    return {...o};
  }
  %PrepareFunctionForOptimization(clone);
  assertEquals(a, clone(b));
  assertEquals(a, clone(b));
  assertEquals(a.constructor, clone(b).constructor);
}

test({});
test({}, false);
test({}, 1.1);
test({}, 2);
test({}, new function(){});
test({}, test);
test({}, {}.__proto__);
test({}, new Proxy({}, function(){}));
test({a: "a"}, new Proxy({a: "a"}, function(){}));
test({}, BigInt(2));
test({}, Symbol("ab"));
test({0: "a", 1: "b"}, "ab");
