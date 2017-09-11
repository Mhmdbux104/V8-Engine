// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --max-inlining-levels=999 --max-inlined-bytecode-size=99999 --min-inlining-frequency=0 --max-inlined-bytecode-size-cumulative=99999

"use strict";

function f(x) {
  return x;
}

function g(x) {
  return false ? 0 : f(x, 1);
}

function h(x) {
  var z = g(x, 1);
  return z + 1;
}


h(1);
h(1);
%OptimizeFunctionOnNextCall(h);
h("a");
