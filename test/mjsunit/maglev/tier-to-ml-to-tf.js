// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev --no-stress-opt

function f(x) {
  var y = 0;
  for (var i = 0; i < x; i++) {
    y = 1;
  }
  return y;
}

function g() {
  // Test that normal tiering (without OptimizeFooOnNextCall) works.
  // We test the entire pipeline, i.e. Ignition-SP-ML-TF.
  for (let i = 0; i < 1000; i++) {
    f(10);
    if (%ActiveTierIsTurbofan(f)) break;
  }
}
%NeverOptimizeFunction(g);

g();

assertTrue(%ActiveTierIsTurbofan(f));
