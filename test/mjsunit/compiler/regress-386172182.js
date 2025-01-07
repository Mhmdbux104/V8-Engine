// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

const byteView = new DataView(new ArrayBuffer(4));

function foo() {
  byteView.setFloat32(0,-NaN);
}

%PrepareFunctionForOptimization(foo);
foo();
assertEquals(255, byteView.getUint8(0));

%OptimizeFunctionOnNextCall(foo);
foo();
assertEquals(255, byteView.getUint8(0));
