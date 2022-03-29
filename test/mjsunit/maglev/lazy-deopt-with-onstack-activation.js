// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --maglev

var x = 1;
var do_change = false;

function g() {
  if (do_change) {
    x = 2;
    return 40;
  }
  return 30;
}

function f(o) {
  // No CallUndefined support as of when this was written, so call g() as a
  // property.
  return o.g() + x;
}

%PrepareFunctionForOptimization(f);
assertEquals(31, f({g}));

%OptimizeMaglevOnNextCall(f);
assertEquals(31, f({g}));

// Trigger a lazy deopt on the next g() call.
do_change = true;
assertEquals(42, f({g}));
