// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Script mutator: using shuffled mutators
// Script mutator: extra VariableMutator
// Original: mutation_order/input.js
try {
  var __v_0 = /* NumberMutator: Replaced 1 with 0 */0;
} catch (e) {}
try {
  var __v_1 = 'str';
} catch (e) {}
try {
  var __v_2 = undefined;
} catch (e) {}
try {
  var __v_3 = {
    /* NumberMutator: Replaced 0 with 8 */8: /* NumberMutator: Replaced 1 with -12 */-12
  };
} catch (e) {}
function __f_0(__v_4, __v_5) {
  try {
    return __v_4 + __v_5;
  } catch (e) {}
}
try {
  %PrepareFunctionForOptimization(__f_0);
} catch (e) {}
try {
  __f_0(__v_0, /* NumberMutator: Replaced 3 with 10 */10);
} catch (e) {}
try {
  __f_0(__v_0, /* NumberMutator: Replaced 3 with -7 */-7);
} catch (e) {}
try {
  %OptimizeFunctionOnNextCall(__f_0);
} catch (e) {}
try {
  /* FunctionCallMutator: Optimizing __f_0 */__f_0(__v_0, /* NumberMutator: Replaced 3 with 3 */3);
} catch (e) {}
function __f_1(__v_6) {
  try {
    return /* FunctionCallMutator: Replaced __f_0 with __f_1 */__f_1(__v_6, __v_6);
  } catch (e) {}
}
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_1 */__f_1('foo', __v_1);
} catch (e) {}
try {
  /* FunctionCallMutator: Replaced __f_1 with __f_0 */__f_0(/* NumberMutator: Replaced 2 with 15 */15, __f_0(__v_0, __v_1));
} catch (e) {}
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_1 */__f_1(__v_0, __v_1);
} catch (e) {}
try {
  /* FunctionCallMutator: Replaced __f_1 with __f_0 */__f_0(__v_1, /* NumberMutator: Replaced 3 with 4 */4);
} catch (e) {}
