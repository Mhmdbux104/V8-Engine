// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --maglev --allow-natives-syntax

function f(x) {
  x++; // Making sure {x} has a Float64 alternative
  let phi = x || 0; // Creating a Phi whose inputs are Smi and Float64
  phi + 1; // Float64 operation with {phi}, which will cause insert a
           // CheckedFloat64Unbox(phi)
  phi << 4; // Int operation with {phi}, which will produce a
            // TruncateNumberToInt32(phi)
}

%PrepareFunctionForOptimization(f);
f(1.5);
%OptimizeMaglevOnNextCall(f);
f(1.5);
