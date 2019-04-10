// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

var a = [];
Object.defineProperty(a, 'length', { writable: false });


function f() {
  var o = { __proto__ : a };
  o.push;
}

f();
f();
%OptimizeFunctionOnNextCall(f);

a[0] = 1.1;
f();
assertEquals(undefined, a[0]);
