// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

function f(a,b) {
  a%b
};

%PrepareFunctionForOptimization(f);
f(1, 2);
%OptimizeFunctionOnNextCall(f);
f(1, 2);

f({ toString : function() { %DeoptimizeFunction(f); }});
