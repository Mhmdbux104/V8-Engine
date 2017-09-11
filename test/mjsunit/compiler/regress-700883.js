// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --max-inlining-levels=999 --max-inlined-bytecode-size=99999 --min-inlining-frequency=0 --max-inlined-bytecode-size-cumulative=99999

function add(x) {
 return x + x;
}

add(0);
add(1);

var min = Math.min;
function foo(x) {
 x = x|0;
 let y = add(x ? 800000000000 : NaN);
 return min(y, x);
}

foo();
%OptimizeFunctionOnNextCall(foo);
foo();
