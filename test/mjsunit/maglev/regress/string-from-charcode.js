// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev

function foo(a1, a2) {
  const v7 = a1;
  const v8 = a1;
  const v9 = a2 - 6;
  const v10 = a1;
  const v11 = a1;
  const v12 = a1;
  const v13 = ~a2;
  const v14 = ~a2;
  const v15 = a1;
  const v17 = a1;
  const v18 = -1;
  const v19 = a1;
  const v21 = a1;
  const v22 = a1;
  try {
    a2(24, v17);
  } catch (e24) {
    const v25 = e24.stack;
    try {
      v25.fixed();
    } catch (e27) {
    }
    const v28 = v25.constructor;
    v28.fromCharCode(v18);
    v28();
    try {
      v25.charAt(v14);
    } catch (e32) {
      const t30 = e32.constructor;
      t30(v15);
    }
    const v35 = v25.substring();
    const v36 = v35.bold(v35);
    const t35 = v35.constructor;
    t35(v36, v22);
    const v39 = e24.constructor;
    const v41 = v39().message;
    try {
      v41.toLocaleUpperCase(foo, 6);
    } catch (e43) {
      e43.e = v7;
    }
    const v45 = v39(v25, v10).constructor;
    const v46 = v45(v19);
    v45(v13);
    try {
      const v48 = e24.constructor;
      const t49 = v48().constructor;
      const t50 = t49();
      t50.a = v21;
      const v52 = v48(v12);
      try {
        v52.EPSILON;
      } catch (e54) {
        const t56 = e54.constructor;
        const v56 = t56(v21, e54, v19, v48, v46);
        v56.a = v11;
        const t59 = v56.constructor;
        t59(v8);
      }
      const v59 = v52.stack;
      const t63 = v59.__defineGetter__;
      t63(foo, v17);
      v59.push(v9);
    } catch (e63) {
      with (1000) {
        const o65 = {
        };
        o65.c = v25;
      }
    }
  }
}

%PrepareFunctionForOptimization(foo);
foo();
%OptimizeMaglevOnNextCall(foo);
foo();
