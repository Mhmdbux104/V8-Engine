// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

//Script mutator: using extra mutations
//Script mutator: using shuffled mutators

// Original: mutation_order/input.js
try {
  var __v_0 =
  /* NumberMutator: Replaced 1 with -130 */
  -130;
} catch (e) {}

try {
  var __v_1 = 'str';
} catch (e) {}

try {
  var __v_2 = undefined;
} catch (e) {}

try {
  var __v_3 = {
    /* NumberMutator: Replaced 0 with 1590 */
    1590:
    /* NumberMutator: Replaced 1 with -10 */
    -10
  };
} catch (e) {}

function __f_0(__v_4, __v_5) {
  return (
    /* VariableMutator: Replaced __v_4 with __v_5 */

    /* VariableMutator: Replaced __v_4 with __v_4 */
    __v_5 +
    /* VariableMutator: Replaced __v_2 with __v_5 */

    /* VariableMutator: Replaced __v_5 with __v_2 */
    __v_5
  );
}

/* ExpressionMutator: Cloned sibling */
try {
  /* FunctionCallMutator: Replaced __f_1 with __f_1 */
  __f_1(
  /* NumberMutator: Replaced 2 with 0 */
  0, __f_0(
  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_0 */
  __v_3,
  /* VariableMutator: Replaced __v_3 with __v_0 */

  /* VariableMutator: Replaced __v_1 with __v_3 */
  __v_0));
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_0 */
  __f_0(
  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_0 */
  __v_3,
  /* NumberMutator: Replaced 3 with -11 */
  -11);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_0(
  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_2,
  /* NumberMutator: Replaced 3 with -5 */
  -5);
} catch (e) {}

try {
  __f_0(__v_2, -5);
} catch (e) {}

function __f_1(__v_6) {
  return (
    /* FunctionCallMutator: Compiling baseline __f_0 */
    %CompileBaseline(__f_0), __f_0(
    /* VariableMutator: Replaced __v_2 with __v_6 */

    /* VariableMutator: Replaced __v_6 with __v_2 */
    __v_6,
    /* VariableMutator: Replaced __v_6 with __v_2 */

    /* VariableMutator: Replaced __v_6 with __v_6 */
    __v_2)
  );
}

/* ExpressionMutator: Repeated */
try {
  __f_1(
  /* NumberMutator: Replaced 2 with 7 */
  7, __f_0(
  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_2,
  /* VariableMutator: Replaced __v_3 with __v_0 */
  __v_0));
} catch (e) {}

try {
  __f_1(0, __f_0(__v_3, __v_0));
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_1 */
  __f_1(
  /* VariableMutator: Replaced __v_1 with __v_0 */

  /* VariableMutator: Replaced __v_0 with __v_1 */
  __v_0,
  /* VariableMutator: Replaced __v_1 with __v_3 */

  /* VariableMutator: Replaced __v_1 with __v_1 */
  __v_3);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_1(
  /* VariableMutator: Replaced __v_1 with __v_1 */
  __v_1,
  /* VariableMutator: Replaced __v_1 with __v_3 */
  __v_3);
} catch (e) {}

try {
  __f_1(__v_1, __v_3);
} catch (e) {}

try {
  /* FunctionCallMutator: Replaced __f_1 with __f_0 */
  __f_0(
  /* NumberMutator: Replaced 2 with -9 */
  -9,
  /* NumberMutator: Replaced 3 with -13 */
  -13);
} catch (e) {}
