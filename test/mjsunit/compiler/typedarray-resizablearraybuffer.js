// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab --allow-natives-syntax --turbofan

"use strict";

d8.file.execute('test/mjsunit/typedarray-helpers.js');


(function Test_RAB_LengthTracking_Int8Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new Int8Array(rab);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(16, GetLength(ta));
    assertEquals(16, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(16, GetLength(ta));
    rab.resize(32);
    assertEquals(32, GetLength(ta));
    rab.resize(9);
    assertEquals(9, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_LengthTracking_Uint32Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new Uint32Array(rab);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(4, GetLength(ta));
    assertEquals(4, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(4, GetLength(ta));
    rab.resize(32);
    assertEquals(8, GetLength(ta));
    rab.resize(9);
    assertEquals(2, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_LengthTracking_Float64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new Float64Array(rab);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(2, GetLength(ta));
    assertEquals(2, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(2, GetLength(ta));
    rab.resize(32);
    assertEquals(4, GetLength(ta));
    rab.resize(9);
    assertEquals(1, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_LengthTracking_BigInt64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new BigInt64Array(rab);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(2, GetLength(ta));
    assertEquals(2, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(2, GetLength(ta));
    rab.resize(32);
    assertEquals(4, GetLength(ta));
    rab.resize(9);
    assertEquals(1, GetLength(ta));
    assertOptimized(GetLength);
}());



(function Test_RAB_LengthTrackingWithOffset_Int8Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new Int8Array(rab, 8);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(8, GetLength(ta));
    assertEquals(8, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(8, GetLength(ta));
    rab.resize(34);
    assertEquals(26, GetLength(ta));
    rab.resize(9);
    assertEquals(1, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(7);
    assertEquals(0, GetLength(ta));
    rab.resize(6);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(10, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_LengthTrackingWithOffset_Uint32Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new Uint32Array(rab, 8);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(2, GetLength(ta));
    assertEquals(2, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(2, GetLength(ta));
    rab.resize(34);
    assertEquals(6, GetLength(ta));
    rab.resize(9);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(7);
    assertEquals(0, GetLength(ta));
    rab.resize(6);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(2, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_LengthTrackingWithOffset_Float64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new Float64Array(rab, 8);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(1, GetLength(ta));
    assertEquals(1, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(1, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(9);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(7);
    assertEquals(0, GetLength(ta));
    rab.resize(6);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(1, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_LengthTrackingWithOffset_BigInt64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new BigInt64Array(rab, 8);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(1, GetLength(ta));
    assertEquals(1, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(1, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(9);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(7);
    assertEquals(0, GetLength(ta));
    rab.resize(6);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(1, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());


(function Test_RAB_FixedLength_Int8Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(32, 40);
    const ta = new Int8Array(rab, 0, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(9);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(3);
    assertEquals(3, GetLength(ta));
    rab.resize(2);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_FixedLength_Uint32Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(32, 40);
    const ta = new Uint32Array(rab, 0, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(19);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(12);
    assertEquals(3, GetLength(ta));
    rab.resize(11);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_FixedLength_Float64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(32, 40);
    const ta = new Float64Array(rab, 0, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(29);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(24);
    assertEquals(3, GetLength(ta));
    rab.resize(23);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(28);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_FixedLength_BigInt64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(32, 40);
    const ta = new BigInt64Array(rab, 0, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(29);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(24);
    assertEquals(3, GetLength(ta));
    rab.resize(23);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(28);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());


(function Test_RAB_FixedLengthWithOffset_Int8Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(32, 40);
    const ta = new Int8Array(rab, 8, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(19);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(11);
    assertEquals(3, GetLength(ta));
    rab.resize(10);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_FixedLengthWithOffset_Uint32Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(32, 40);
    const ta = new Uint32Array(rab, 8, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(29);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(20);
    assertEquals(3, GetLength(ta));
    rab.resize(19);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(28);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_FixedLengthWithOffset_Float64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(36, 40);
    const ta = new Float64Array(rab, 8, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    rab.resize(40);
    assertEquals(3, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(32);
    assertEquals(3, GetLength(ta));
    rab.resize(31);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(38);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_FixedLengthWithOffset_BigInt64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(36, 40);
    const ta = new BigInt64Array(rab, 8, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    rab.resize(40);
    assertEquals(3, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(32);
    assertEquals(3, GetLength(ta));
    rab.resize(31);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(38);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());


/*
const rab2 = CreateResizableArrayBuffer(16, 40);
//const rab = new ArrayBuffer(16);
const i32a = new Int32Array(rab2);
%PrepareFunctionForOptimization(TypedArrayLength2);
assertEquals(4, TypedArrayLength2(i32a));
assertEquals(4, TypedArrayLength2(i32a));
%OptimizeFunctionOnNextCall(TypedArrayLength2);
assertEquals(4, TypedArrayLength2(i32a));
assertOptimized(TypedArrayLength2);
rab2.resize(29);
assertEquals(7, TypedArrayLength2(i32a));
assertOptimized(TypedArrayLength2);
rab2.resize(3);
assertEquals(0, TypedArrayLength2(i32a));
assertOptimized(TypedArrayLength2);
*/
/*
(function TypedArrayLength() {
  for(let ctor of ctors) {
    // We have to make sure that we construct a new string for each case to
    // prevent the compiled function from being reused with spoiled feedback.
    const test = new Function('\
      const rab = CreateResizableArrayBuffer(16, 40); \
      const ta = new ' + ctor.name + '(rab); \
      rab.resize(32); \
      return ta.length;');

    %PrepareFunctionForOptimization(test);
    assertEquals(32 / ctor.BYTES_PER_ELEMENT, test(ctor));
    assertEquals(32 / ctor.BYTES_PER_ELEMENT, test(ctor));
    %OptimizeFunctionOnNextCall(test);
    assertEquals(32 / ctor.BYTES_PER_ELEMENT, test(ctor));
    assertOptimized(test);
  }
})();
*/

(function Test_GSAB_LengthTracking_Int8Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(16, 40);
    const ta = new Int8Array(gsab);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(16, GetLength(ta));
    assertEquals(16, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(16, GetLength(ta));
    gsab.grow(32);
    assertEquals(32, GetLength(ta));
    gsab.grow(40);
    assertEquals(40, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_LengthTracking_Uint32Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(16, 40);
    const ta = new Uint32Array(gsab);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(4, GetLength(ta));
    assertEquals(4, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(4, GetLength(ta));
    gsab.grow(32);
    assertEquals(8, GetLength(ta));
    gsab.grow(40);
    assertEquals(10, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_LengthTracking_Float64Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(16, 40);
    const ta = new Float64Array(gsab);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(2, GetLength(ta));
    assertEquals(2, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(2, GetLength(ta));
    gsab.grow(32);
    assertEquals(4, GetLength(ta));
    gsab.grow(40);
    assertEquals(5, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_LengthTracking_BigInt64Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(16, 40);
    const ta = new BigInt64Array(gsab);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(2, GetLength(ta));
    assertEquals(2, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(2, GetLength(ta));
    gsab.grow(32);
    assertEquals(4, GetLength(ta));
    gsab.grow(40);
    assertEquals(5, GetLength(ta));
    assertOptimized(GetLength);
}());


(function Test_RAB_LengthTrackingWithOffset_Int8Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new Int8Array(rab, 8);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(8, GetLength(ta));
    assertEquals(8, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(8, GetLength(ta));
    rab.resize(34);
    assertEquals(26, GetLength(ta));
    rab.resize(9);
    assertEquals(1, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(7);
    assertEquals(0, GetLength(ta));
    rab.resize(6);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(10, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_LengthTrackingWithOffset_Uint32Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new Uint32Array(rab, 8);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(2, GetLength(ta));
    assertEquals(2, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(2, GetLength(ta));
    rab.resize(34);
    assertEquals(6, GetLength(ta));
    rab.resize(9);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(7);
    assertEquals(0, GetLength(ta));
    rab.resize(6);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(2, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_LengthTrackingWithOffset_Float64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new Float64Array(rab, 8);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(1, GetLength(ta));
    assertEquals(1, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(1, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(9);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(7);
    assertEquals(0, GetLength(ta));
    rab.resize(6);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(1, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_RAB_LengthTrackingWithOffset_BigInt64Array() {
    function GetLength(ta) { return ta.length; }

    const rab = CreateResizableArrayBuffer(16, 40);
    const ta = new BigInt64Array(rab, 8);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(1, GetLength(ta));
    assertEquals(1, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(1, GetLength(ta));
    rab.resize(34);
    assertEquals(3, GetLength(ta));
    rab.resize(9);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);

    // Test out of bounds access.
    rab.resize(7);
    assertEquals(0, GetLength(ta));
    rab.resize(6);
    // Out of bounds access should return 0.
    assertEquals(0, GetLength(ta));
    rab.resize(18);
    assertEquals(1, GetLength(ta));
    assertOptimized(GetLength);

    // Test detached access.
    %ArrayBufferDetach(rab);
    assertEquals(0, GetLength(ta));
    assertOptimized(GetLength);
}());


(function Test_GSAB_FixedLength_Int8Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(32, 40);
    const ta = new Int8Array(gsab, 0, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    gsab.grow(34);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_FixedLength_Uint32Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(32, 40);
    const ta = new Uint32Array(gsab, 0, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    gsab.grow(34);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_FixedLength_Float64Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(32, 40);
    const ta = new Float64Array(gsab, 0, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    gsab.grow(34);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_FixedLength_BigInt64Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(32, 40);
    const ta = new BigInt64Array(gsab, 0, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    gsab.grow(34);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_FixedLengthWithOffset_Int8Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(32, 40);
    const ta = new Int8Array(gsab, 8, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    gsab.grow(34);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_FixedLengthWithOffset_Uint32Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(32, 40);
    const ta = new Uint32Array(gsab, 8, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    gsab.grow(34);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_FixedLengthWithOffset_Float64Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(36, 40);
    const ta = new Float64Array(gsab, 8, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    gsab.grow(40);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);
}());

(function Test_GSAB_FixedLengthWithOffset_BigInt64Array() {
    function GetLength(ta) { return ta.length; }

    const gsab = CreateGrowableSharedArrayBuffer(36, 40);
    const ta = new BigInt64Array(gsab, 8, 3);

    %PrepareFunctionForOptimization(GetLength);
    assertEquals(3, GetLength(ta));
    assertEquals(3, GetLength(ta));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(3, GetLength(ta));
    gsab.grow(40);
    assertEquals(3, GetLength(ta));
    assertOptimized(GetLength);
}());
