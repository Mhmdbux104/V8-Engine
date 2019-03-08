// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

let target = {0:42, a:42};

let proxy = new Proxy(target, {
  has: function() { return false; },
});

Object.preventExtensions(target);

function test1() {
  0 in proxy;
}

assertThrows(test1, TypeError);
assertThrows(test1, TypeError);
%OptimizeFunctionOnNextCall(test1);
assertThrows(test1, TypeError);

function test2(){
  "a" in proxy;
}

assertThrows(test2, TypeError);
assertThrows(test2, TypeError);
%OptimizeFunctionOnNextCall(test2);
assertThrows(test2, TypeError);
