// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

for (var X = 0; X < 7452; ++X)
  //[(Z) => 0, [, 2147483648 ][0]].includes('', -0);
 assertFalse( [(Z) => 0, [, 2147483648 ][0]].includes('', -0));

/*
function foo() {
for (var X = 0; X < 7452; ++X)
  [(Z) => 0, [, 2147483648 ][0]].includes('', -0);
return false;
}

assertFalse(foo());
*/
/*
assertFalse(foo());
%OptimizeFunctionOnNextCall(foo);
assertFalse(foo());
*/
