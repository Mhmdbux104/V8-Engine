// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --fuzzing --no-turbofan --no-maglev

const v = `
  function f6() {
    try { f6(); } catch (e) { return; }
    function f9() {
      class C15 {};
      class C16 extends C15 {
        static {
          super.h;
          for (let i = 0; i < 0; i++) {
            class C19 {}
          }
        }
      }
    }
    %PrepareFunctionForOptimization(f9);
    %OptimizeFunctionOnNextCall(f9);

    f9();
  }
  f6();
`;
eval(v);
