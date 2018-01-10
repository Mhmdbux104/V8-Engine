// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt

function __f_11() {
  let __v_16 = "0123";
    return (__v_16.charAt(1 + 4294967295));
}
__f_11();
__f_11();
%OptimizeFunctionOnNextCall(__f_11);
assertEquals("", __f_11());

function __f_12() {
  let __v_16 = "0123";
    return (__v_16.charCodeAt(1 + 4294967295));
}
__f_12();
__f_12();
%OptimizeFunctionOnNextCall(__f_12);
assertEquals(NaN, __f_12());
