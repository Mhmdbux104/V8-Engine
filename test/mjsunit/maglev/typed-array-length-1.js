// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev --no-always-turbofan

function f() {
  let a = new Uint8Array(100);
  for (let i = 0; i < a.length; ++i) {
    a[i] = 1;
  }
  return a;
}

%PrepareFunctionForOptimization(f);

f();

%OptimizeMaglevOnNextCall(f);
const a = f();
assertEquals(100, a.length);
assertTrue(isMaglevved(f));

// FIXME: test that this deopts if we pass a too large array....
// FIXME: argh, and we can run that test only on 64 archs, how do i do that?

// FIXME: the same test with a larger-than-int32 array to begin with
