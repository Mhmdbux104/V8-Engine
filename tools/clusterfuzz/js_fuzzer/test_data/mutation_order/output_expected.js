// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Script mutator: using shuffled mutators
// Script mutator: extra ArrayMutator
// Script mutator: extra VariableMutator
// Script mutator: extra ExpressionMutator
// Script mutator: extra ArrayMutator
// Original: mutation_order/input.js
try {
  var __v_0 = /* NumberMutator: Replaced 1 with -12 */-12;
} catch (e) {}
try {
  var __v_1 = 'str';
} catch (e) {}
try {
  var __v_2 = undefined;
} catch (e) {}
try {
  var __v_3 = {
    /* NumberMutator: Replaced 0 with 131 */131: /* NumberMutator: Replaced 1 with 1591 */1591
  };
} catch (e) {}
function __f_0(__v_4, __v_5) {
  try {
    return __v_4 + __v_5;
  } catch (e) {}
}
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_1 */__f_1(__v_0, /* NumberMutator: Replaced 3 with -8 */-8);
} catch (e) {}
function __f_1(__v_6) {
  try {
    return /* FunctionCallMutator: Replaced __f_0 with __f_1 */__f_1(__v_6, __v_6);
  } catch (e) {}
}
try {
  /* FunctionCallMutator: Run to stack limit __f_0 */runNearStackLimit(() => {
    try {
      return __f_0('foo', __v_1);
    } catch (e) {}
  });
} catch (e) {}
try {
  /* FunctionCallMutator: Run to stack limit __f_1 */runNearStackLimit(() => {
    try {
      return __f_1(/* NumberMutator: Replaced 2 with -12 */-12, __f_0(__v_0, __v_1));
    } catch (e) {}
  });
} catch (e) {}
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_1 */__f_1(__v_0, __v_1);
} catch (e) {}
try {
  /* FunctionCallMutator: Run to stack limit __f_1 */runNearStackLimit(() => {
    return __f_1(__v_1, /* NumberMutator: Replaced 3 with -5 */-5);
  });
} catch (e) {}
