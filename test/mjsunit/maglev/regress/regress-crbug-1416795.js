// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --maglev --allow-natives-syntax

function v1() {
  const v13 = Math.exp(0);
  const v14 = 0 != v13;
  let v15 = v14 ? 0 : v13;
  const v16 = { "d" : v15 };
  const v17 = --v15;
}

%PrepareFunctionForOptimization(v1);
v1();
%OptimizeMaglevOnNextCall(v1);
v1();
