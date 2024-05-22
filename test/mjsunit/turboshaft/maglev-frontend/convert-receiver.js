// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turboshaft-from-maglev --turbofan

var object = { f: function() { return 42; }, x: 42 };
delete object.x;

function call_f(o) {
  return o.f();
}

%PrepareFunctionForOptimization(call_f);
assertEquals(42, call_f(object));
%OptimizeFunctionOnNextCall(call_f);
assertEquals(42, call_f(object));
assertOptimized(call_f);
