// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab --allow-natives-syntax --turbofan
// Flags: --no-always-turbofan


"use strict";

d8.file.execute('test/mjsunit/typedarray-helpers.js');

function FillBuffer(buffer) {
    const view = new Uint8Array(buffer);
    for(let i = 0; i < view.length; ++i) {
        view[i] = i;
    }
}
%NeverOptimizeFunction(FillBuffer);

// TODO(nicohartmann@): Remove this.
function PrintBuffer(buffer) {
    const view = new Uint8Array(buffer);
    for(let i = 0; i < 32; ++i) {
        console.log(`[${i}]: ${view[i]}`)
    }
}
%NeverOptimizeFunction(PrintBuffer);

function asU16(index) {
    const start = index * 2;
    // big endian:
    return (start + 1) * 256 + start;
}
%NeverOptimizeFunction(asU16);

function asU32(index) {
    const start = index * 4;
    // little endian:
    //return ((((start * 256) + start + 1) * 256) + start + 2) * 256 + start + 3;
    // big endian:
    return (((start + 3) * 256 + start + 2) * 256 + start + 1) * 256 + start;
}
%NeverOptimizeFunction(asU32);

function asF32(index) {
    const start = index * 4;
    const ab = new ArrayBuffer(4);
    const ta = new Uint8Array(ab);
    for(let i = 0; i < 4; ++i) ta[i] = start + i;
    return new Float32Array(ab)[0];
}
%NeverOptimizeFunction(asF32);

function asF64(index) {
    const start = index * 8;
    const ab = new ArrayBuffer(8);
    const ta = new Uint8Array(ab);
    for(let i = 0; i < 8; ++i) ta[i] = start + i;
    return new Float64Array(ab)[0];
}
%NeverOptimizeFunction(asF64);

function asB64(index) {
    const start = index * 8;
    let result = 0n;
    // little endian:
//    for(let i = 0; i < 8; ++i) {
//        result = result << 8n;
//        result += BigInt(start + i);
//    }
    // big endian:
    for(let i = 0; i < 8; ++i) {
        result = result << 8n;
        result += BigInt(start + 7 - i);
    }
    return result;
}
%NeverOptimizeFunction(asB64);


(function () {
    function Read_RAB_LengthTracking_Int8Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_LengthTracking_Int8Array;

    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    const ta = new Int8Array(rab);

    %PrepareFunctionForOptimization(Get);
    assertEquals(0, Get(ta, 0));
    assertEquals(15, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(0, Get(ta, 0));
    assertEquals(15, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(0, Get(ta, 0));
    assertEquals(15, Get(ta, 15));
    assertEquals(16, Get(ta, 16));
    assertEquals(31, Get(ta, 31));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(0, Get(ta, 0));
    assertEquals(8, Get(ta, 8));
    assertEquals(undefined, Get(ta, 9));
    assertEquals(undefined, Get(ta, 15));
    assertOptimized(Get);
}());

(function () {
    function Read_RAB_LengthTracking_Uint32Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_LengthTracking_Uint32Array;

    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    const ta = new Uint32Array(rab);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asU32(0), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asU32(0), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asU32(0), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 3));
    assertEquals(asU32(7), Get(ta, 7));
    assertEquals(undefined, Get(ta, 8));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(asU32(0), Get(ta, 0));
    assertEquals(asU32(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
}());


(function () {
    function Read_RAB_LengthTracking_Float64Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_LengthTracking_Float64Array;

    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    const ta = new Float64Array(rab);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asF64(0), Get(ta, 0));
    assertEquals(asF64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asF64(0), Get(ta, 0));
    assertEquals(asF64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asF64(0), Get(ta, 0));
    assertEquals(asF64(1), Get(ta, 1));
    assertEquals(asF64(3), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(asF64(0), Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
}());


(function () {
    function Read_RAB_LengthTracking_BigInt64Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_LengthTracking_BigInt64Array;

    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    const ta = new BigInt64Array(rab);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asB64(0), Get(ta, 0));
    assertEquals(asB64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asB64(0), Get(ta, 0));
    assertEquals(asB64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asB64(0), Get(ta, 0));
    assertEquals(asB64(1), Get(ta, 1));
    assertEquals(asB64(3), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(asB64(0), Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
}());

(function () {
    function Read_TA_RAB_LengthTracking_Mixed(ta, index) { return ta[index]; }
    const Get = Read_TA_RAB_LengthTracking_Mixed;

    const ab = new ArrayBuffer(16);
    FillBuffer(ab);
    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    let ta_int8 = new Int8Array(ab);
    let ta_uint16 = new Uint16Array(rab);
    let ta_float32 = new Float32Array(ab);
    let ta_float64 = new Float64Array(rab);

    // Train with feedback for all elements kinds.
    %PrepareFunctionForOptimization(Get);
    assertEquals(0, Get(ta_int8, 0));
    assertEquals(3, Get(ta_int8, 3));
    assertEquals(15, Get(ta_int8, 15));
    assertEquals(undefined, Get(ta_int8, 16));
    assertEquals(undefined, Get(ta_int8, 32));
    assertEquals(asU16(0), Get(ta_uint16, 0));
    assertEquals(asU16(3), Get(ta_uint16, 3));
    assertEquals(asU16(7), Get(ta_uint16, 7));
    assertEquals(undefined, Get(ta_uint16, 8));
    assertEquals(undefined, Get(ta_uint16, 12));
    assertEquals(asF32(0), Get(ta_float32, 0));
    assertEquals(asF32(3), Get(ta_float32, 3));
    assertEquals(undefined, Get(ta_float32, 4));
    assertEquals(undefined, Get(ta_float32, 12));
    assertEquals(asF64(0), Get(ta_float64, 0));
    assertEquals(asF64(1), Get(ta_float64, 1));
    assertEquals(undefined, Get(ta_float64, 2));
    assertEquals(undefined, Get(ta_float64, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(0, Get(ta_int8, 0));
    assertEquals(3, Get(ta_int8, 3));
    assertEquals(15, Get(ta_int8, 15));
    assertEquals(undefined, Get(ta_int8, 16));
    assertEquals(undefined, Get(ta_int8, 32));
    assertEquals(asU16(0), Get(ta_uint16, 0));
    assertEquals(asU16(3), Get(ta_uint16, 3));
    assertEquals(asU16(7), Get(ta_uint16, 7));
    assertEquals(undefined, Get(ta_uint16, 8));
    assertEquals(undefined, Get(ta_uint16, 12));
    assertEquals(asF32(0), Get(ta_float32, 0));
    assertEquals(asF32(3), Get(ta_float32, 3));
    assertEquals(undefined, Get(ta_float32, 4));
    assertEquals(undefined, Get(ta_float32, 12));
    assertEquals(asF64(0), Get(ta_float64, 0));
    assertEquals(asF64(1), Get(ta_float64, 1));
    assertEquals(undefined, Get(ta_float64, 2));
    assertEquals(undefined, Get(ta_float64, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(0, Get(ta_int8, 0));
    assertEquals(3, Get(ta_int8, 3));
    assertEquals(15, Get(ta_int8, 15));
    assertEquals(undefined, Get(ta_int8, 16));
    assertEquals(undefined, Get(ta_int8, 32));
    assertEquals(asU16(0), Get(ta_uint16, 0));
    assertEquals(asU16(3), Get(ta_uint16, 3));
    assertEquals(asU16(15), Get(ta_uint16, 15));
    assertEquals(undefined, Get(ta_uint16, 16));
    assertEquals(undefined, Get(ta_uint16, 40));
    assertEquals(asF32(0), Get(ta_float32, 0));
    assertEquals(asF32(3), Get(ta_float32, 3));
    assertEquals(undefined, Get(ta_float32, 4));
    assertEquals(undefined, Get(ta_float32, 12));
    assertEquals(asF64(0), Get(ta_float64, 0));
    assertEquals(asF64(1), Get(ta_float64, 1));
    assertEquals(asF64(3), Get(ta_float64, 3));
    assertEquals(undefined, Get(ta_float64, 4));
    assertEquals(undefined, Get(ta_float64, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(0, Get(ta_int8, 0));
    assertEquals(3, Get(ta_int8, 3));
    assertEquals(15, Get(ta_int8, 15));
    assertEquals(undefined, Get(ta_int8, 16));
    assertEquals(undefined, Get(ta_int8, 32));
    assertEquals(asU16(0), Get(ta_uint16, 0));
    assertEquals(asU16(3), Get(ta_uint16, 3));
    assertEquals(undefined, Get(ta_uint16, 4));
    assertEquals(undefined, Get(ta_uint16, 12));
    assertEquals(asF32(0), Get(ta_float32, 0));
    assertEquals(asF32(3), Get(ta_float32, 3));
    assertEquals(undefined, Get(ta_float32, 4));
    assertEquals(undefined, Get(ta_float32, 12));
    assertEquals(asF64(0), Get(ta_float64, 0));
    assertEquals(undefined, Get(ta_float64, 1));
    assertEquals(undefined, Get(ta_float64, 12));
    assertOptimized(Get);

    // Call with a different map to trigger deoptimization. We use this
    // to verify that we have actually specialized on the above maps only.
    let ta_uint8 = new Uint8Array(rab);
    Get(7, Get(ta_uint8, 7));
    assertUnoptimized(Get);
}());


(function () {
    function Read_RAB_LengthTrackingWithOffset_Int8Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_LengthTrackingWithOffset_Int8Array;

    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    const ta = new Int8Array(rab, 8);

    %PrepareFunctionForOptimization(Get);
    assertEquals(8, Get(ta, 0));
    assertEquals(15, Get(ta, 7));
    assertEquals(undefined, Get(ta, 8));
    assertEquals(undefined, Get(ta, 32));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(8, Get(ta, 0));
    assertEquals(15, Get(ta, 7));
    assertEquals(undefined, Get(ta, 8));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(8, Get(ta, 0));
    assertEquals(15, Get(ta, 7));
    assertEquals(16, Get(ta, 8));
    assertEquals(31, Get(ta, 23));
    assertEquals(undefined, Get(ta, 24));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(8, Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 9));
    assertEquals(undefined, Get(ta, 15));
    assertOptimized(Get);
    rab.resize(7);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 7));
    assertOptimized(Get);
}());

(function () {
    function Read_RAB_LengthTrackingWithOffset_Uint32Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_LengthTrackingWithOffset_Uint32Array;

    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    const ta = new Uint32Array(rab, 8);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asU32(2), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asU32(2), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asU32(2), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 1));
    assertEquals(asU32(7), Get(ta, 5));
    assertEquals(undefined, Get(ta, 6));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(7);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 7));
    assertOptimized(Get);
}());


(function () {
    function Read_RAB_LengthTrackingWithOffset_Float64Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_LengthTrackingWithOffset_Float64Array;

    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    const ta = new Float64Array(rab, 8);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asF64(1), Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asF64(1), Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asF64(1), Get(ta, 0));
    assertEquals(asF64(2), Get(ta, 1));
    assertEquals(asF64(3), Get(ta, 2));
    assertEquals(undefined, Get(ta, 3));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(7);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 7));
    assertOptimized(Get);
}());


(function () {
    function Read_RAB_LengthTrackingWithOffset_BigInt64Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_LengthTrackingWithOffset_BigInt64Array;

    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    const ta = new BigInt64Array(rab, 8);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asB64(1), Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asB64(1), Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asB64(1), Get(ta, 0));
    assertEquals(asB64(2), Get(ta, 1));
    assertEquals(asB64(3), Get(ta, 2));
    assertEquals(undefined, Get(ta, 3));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 1));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(7);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 7));
    assertOptimized(Get);
}());

(function () {
    function Read_TA_RAB_LengthTracking_Mixed(ta, index) { return ta[index]; }
    const Get = Read_TA_RAB_LengthTracking_Mixed;

    const ab = new ArrayBuffer(16);
    FillBuffer(ab);
    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    let ta_int8 = new Int8Array(ab);
    let ta_uint16 = new Uint16Array(rab);
    let ta_float32 = new Float32Array(ab);
    let ta_float64 = new Float64Array(rab);

    // Train with feedback for all elements kinds.
    %PrepareFunctionForOptimization(Get);
    assertEquals(0, Get(ta_int8, 0));
    assertEquals(3, Get(ta_int8, 3));
    assertEquals(15, Get(ta_int8, 15));
    assertEquals(undefined, Get(ta_int8, 16));
    assertEquals(undefined, Get(ta_int8, 32));
    assertEquals(asU16(0), Get(ta_uint16, 0));
    assertEquals(asU16(3), Get(ta_uint16, 3));
    assertEquals(asU16(7), Get(ta_uint16, 7));
    assertEquals(undefined, Get(ta_uint16, 8));
    assertEquals(undefined, Get(ta_uint16, 12));
    assertEquals(asF32(0), Get(ta_float32, 0));
    assertEquals(asF32(3), Get(ta_float32, 3));
    assertEquals(undefined, Get(ta_float32, 4));
    assertEquals(undefined, Get(ta_float32, 12));
    assertEquals(asF64(0), Get(ta_float64, 0));
    assertEquals(asF64(1), Get(ta_float64, 1));
    assertEquals(undefined, Get(ta_float64, 2));
    assertEquals(undefined, Get(ta_float64, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(0, Get(ta_int8, 0));
    assertEquals(3, Get(ta_int8, 3));
    assertEquals(15, Get(ta_int8, 15));
    assertEquals(undefined, Get(ta_int8, 16));
    assertEquals(undefined, Get(ta_int8, 32));
    assertEquals(asU16(0), Get(ta_uint16, 0));
    assertEquals(asU16(3), Get(ta_uint16, 3));
    assertEquals(asU16(7), Get(ta_uint16, 7));
    assertEquals(undefined, Get(ta_uint16, 8));
    assertEquals(undefined, Get(ta_uint16, 12));
    assertEquals(asF32(0), Get(ta_float32, 0));
    assertEquals(asF32(3), Get(ta_float32, 3));
    assertEquals(undefined, Get(ta_float32, 4));
    assertEquals(undefined, Get(ta_float32, 12));
    assertEquals(asF64(0), Get(ta_float64, 0));
    assertEquals(asF64(1), Get(ta_float64, 1));
    assertEquals(undefined, Get(ta_float64, 2));
    assertEquals(undefined, Get(ta_float64, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(0, Get(ta_int8, 0));
    assertEquals(3, Get(ta_int8, 3));
    assertEquals(15, Get(ta_int8, 15));
    assertEquals(undefined, Get(ta_int8, 16));
    assertEquals(undefined, Get(ta_int8, 32));
    assertEquals(asU16(0), Get(ta_uint16, 0));
    assertEquals(asU16(3), Get(ta_uint16, 3));
    assertEquals(asU16(15), Get(ta_uint16, 15));
    assertEquals(undefined, Get(ta_uint16, 16));
    assertEquals(undefined, Get(ta_uint16, 40));
    assertEquals(asF32(0), Get(ta_float32, 0));
    assertEquals(asF32(3), Get(ta_float32, 3));
    assertEquals(undefined, Get(ta_float32, 4));
    assertEquals(undefined, Get(ta_float32, 12));
    assertEquals(asF64(0), Get(ta_float64, 0));
    assertEquals(asF64(1), Get(ta_float64, 1));
    assertEquals(asF64(3), Get(ta_float64, 3));
    assertEquals(undefined, Get(ta_float64, 4));
    assertEquals(undefined, Get(ta_float64, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(0, Get(ta_int8, 0));
    assertEquals(3, Get(ta_int8, 3));
    assertEquals(15, Get(ta_int8, 15));
    assertEquals(undefined, Get(ta_int8, 16));
    assertEquals(undefined, Get(ta_int8, 32));
    assertEquals(asU16(0), Get(ta_uint16, 0));
    assertEquals(asU16(3), Get(ta_uint16, 3));
    assertEquals(undefined, Get(ta_uint16, 4));
    assertEquals(undefined, Get(ta_uint16, 12));
    assertEquals(asF32(0), Get(ta_float32, 0));
    assertEquals(asF32(3), Get(ta_float32, 3));
    assertEquals(undefined, Get(ta_float32, 4));
    assertEquals(undefined, Get(ta_float32, 12));
    assertEquals(asF64(0), Get(ta_float64, 0));
    assertEquals(undefined, Get(ta_float64, 1));
    assertEquals(undefined, Get(ta_float64, 12));
    assertOptimized(Get);

    // Call with a different map to trigger deoptimization. We use this
    // to verify that we have actually specialized on the above maps only.
    let ta_uint8 = new Uint8Array(rab);
    Get(7, Get(ta_uint8, 7));
    assertUnoptimized(Get);
}());

(function () {
    function Read_RAB_FixedLength_Int8Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_FixedLength_Int8Array;

    const rab = CreateResizableArrayBuffer(32, 40);
    FillBuffer(rab);
    const ta = new Int8Array(rab, 0, 16);

    %PrepareFunctionForOptimization(Get);
    assertEquals(0, Get(ta, 0));
    assertEquals(15, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(0, Get(ta, 0));
    assertEquals(15, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
    rab.resize(40);
    FillBuffer(rab);
    assertEquals(0, Get(ta, 0));
    assertEquals(15, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 8));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(0, Get(ta, 0));
    assertEquals(8, Get(ta, 8));
    assertEquals(13, Get(ta, 13));
    assertEquals(15, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
}());

(function () {
    function Read_RAB_FixedLength_Uint32Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_FixedLength_Uint32Array;

    const rab = CreateResizableArrayBuffer(32, 40);
    FillBuffer(rab);
    const ta = new Uint32Array(rab, 0, 4);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asU32(0), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asU32(0), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asU32(0), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(16);
    FillBuffer(rab);
    assertEquals(asU32(0), Get(ta, 0));
    assertEquals(asU32(3), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
}());


(function () {
    function Read_RAB_FixedLength_Float64Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_FixedLength_Float64Array;

    const rab = CreateResizableArrayBuffer(32, 40);
    FillBuffer(rab);
    const ta = new Float64Array(rab, 0, 2);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asF64(0), Get(ta, 0));
    assertEquals(asF64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asF64(0), Get(ta, 0));
    assertEquals(asF64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asF64(0), Get(ta, 0));
    assertEquals(asF64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(16);
    FillBuffer(rab);
    assertEquals(asF64(0), Get(ta, 0));
    assertEquals(asF64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
}());


(function () {
    function Read_RAB_FixedLength_BigInt64Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_FixedLength_BigInt64Array;

    const rab = CreateResizableArrayBuffer(16, 40);
    FillBuffer(rab);
    const ta = new BigInt64Array(rab, 0, 2);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asB64(0), Get(ta, 0));
    assertEquals(asB64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asB64(0), Get(ta, 0));
    assertEquals(asB64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asB64(0), Get(ta, 0));
    assertEquals(asB64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(16);
    FillBuffer(rab);
    assertEquals(asB64(0), Get(ta, 0));
    assertEquals(asB64(1), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
}());

(function () {
    function Read_RAB_FixedLengthWithOffset_Int8Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_FixedLengthWithOffset_Int8Array;

    const rab = CreateResizableArrayBuffer(32, 40);
    FillBuffer(rab);
    const ta = new Int8Array(rab, 8, 16);

    %PrepareFunctionForOptimization(Get);
    assertEquals(8, Get(ta, 0));
    assertEquals(23, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(8, Get(ta, 0));
    assertEquals(23, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(8, Get(ta, 0));
    assertEquals(23, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 8));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(8, Get(ta, 0));
    assertEquals(23, Get(ta, 15));
    assertEquals(undefined, Get(ta, 16));
    assertEquals(undefined, Get(ta, 32));
    assertOptimized(Get);
}());

(function () {
    function Read_RAB_FixedLengthWithOffset_Uint32Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_FixedLengthWithOffset_Uint32Array;

    const rab = CreateResizableArrayBuffer(32, 40);
    FillBuffer(rab);
    const ta = new Uint32Array(rab, 8, 4);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asU32(2), Get(ta, 0));
    assertEquals(asU32(5), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asU32(2), Get(ta, 0));
    assertEquals(asU32(5), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asU32(2), Get(ta, 0));
    assertEquals(asU32(5), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asU32(2), Get(ta, 0));
    assertEquals(asU32(5), Get(ta, 3));
    assertEquals(undefined, Get(ta, 4));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
}());


(function () {
    function Read_RAB_FixedLengthWithOffset_Float64Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_FixedLengthWithOffset_Float64Array;

    const rab = CreateResizableArrayBuffer(32, 40);
    FillBuffer(rab);
    const ta = new Float64Array(rab, 8, 2);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asF64(1), Get(ta, 0));
    assertEquals(asF64(2), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asF64(1), Get(ta, 0));
    assertEquals(asF64(2), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asF64(1), Get(ta, 0));
    assertEquals(asF64(2), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asF64(1), Get(ta, 0));
    assertEquals(asF64(2), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
}());


(function () {
    function Read_RAB_FixedLengthWithOffset_BigInt64Array(ta, index) { return ta[index]; }
    const Get = Read_RAB_FixedLengthWithOffset_BigInt64Array;

    const rab = CreateResizableArrayBuffer(32, 40);
    FillBuffer(rab);
    const ta = new BigInt64Array(rab, 8, 2);

    %PrepareFunctionForOptimization(Get);
    assertEquals(asB64(1), Get(ta, 0));
    assertEquals(asB64(2), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    %OptimizeFunctionOnNextCall(Get);
    assertEquals(asB64(1), Get(ta, 0));
    assertEquals(asB64(2), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asB64(1), Get(ta, 0));
    assertEquals(asB64(2), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(9);
    assertEquals(undefined, Get(ta, 0));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
    rab.resize(32);
    FillBuffer(rab);
    assertEquals(asB64(1), Get(ta, 0));
    assertEquals(asB64(2), Get(ta, 1));
    assertEquals(undefined, Get(ta, 2));
    assertEquals(undefined, Get(ta, 12));
    assertOptimized(Get);
}());



(function() {
    function GetLength_TA_RAB_LengthTracking_Mixed(ta) { return ta.length; }
    let GetLength = GetLength_TA_RAB_LengthTracking_Mixed;

    const ab = new ArrayBuffer(32);
    const rab = CreateResizableArrayBuffer(16, 40);
    let ta_int8 = new Int8Array(ab);
    let ta_uint16 = new Uint16Array(rab);
    let ta_float32 = new Float32Array(ab);
    let ta_bigint64 = new BigInt64Array(rab);

    // Train with feedback for all elements kinds.
    %PrepareFunctionForOptimization(GetLength);
    assertEquals(32, GetLength(ta_int8));
    assertEquals(8, GetLength(ta_uint16));
    assertEquals(8, GetLength(ta_float32));
    assertEquals(2, GetLength(ta_bigint64));
    %OptimizeFunctionOnNextCall(GetLength);
    assertEquals(32, GetLength(ta_int8));
    assertEquals(8, GetLength(ta_uint16));
    assertEquals(8, GetLength(ta_float32));
    assertEquals(2, GetLength(ta_bigint64));
    assertOptimized(GetLength);
}());

(function() {
  function GetLength_RAB_GSAB_LengthTrackingWithOffset_Mixed(ta) { return ta.length; }
  const GetLength = GetLength_RAB_GSAB_LengthTrackingWithOffset_Mixed;

  const rab = CreateResizableArrayBuffer(16, 40);
  let ta_int8 = new Int8Array(rab);
  let ta_float64 = new Float64Array(rab);

  // Train with feedback for Int8Array and Float64Array.
  %PrepareFunctionForOptimization(GetLength);
  assertEquals(16, GetLength(ta_int8));
  assertEquals(2, GetLength(ta_float64));
  %OptimizeFunctionOnNextCall(GetLength);
  assertEquals(16, GetLength(ta_int8));
  assertEquals(2, GetLength(ta_float64));
  assertOptimized(GetLength);

  let ta_uint32 = new Uint32Array(rab);
  let ta_bigint64 = new BigInt64Array(rab);
  // Calling with Uint32Array will deopt because of the map check on length.
  assertEquals(4, GetLength(ta_uint32));
  assertUnoptimized(GetLength);
  %PrepareFunctionForOptimization(GetLength);
  assertEquals(2, GetLength(ta_bigint64));
  // Recompile with additional feedback for Uint32Array and BigInt64Array.
  %OptimizeFunctionOnNextCall(GetLength);
  assertEquals(2, GetLength(ta_bigint64));
  assertOptimized(GetLength);

  // GetLength handles all four TypedArrays without deopting.
  assertEquals(16, GetLength(ta_int8));
  assertEquals(2, GetLength(ta_float64));
  assertEquals(4, GetLength(ta_uint32));
  assertEquals(2, GetLength(ta_bigint64));
  assertOptimized(GetLength);

  // GetLength handles corresponding gsab-backed TypedArrays without deopting.
  const gsab = CreateGrowableSharedArrayBuffer(16, 40);
  let ta2_uint32 = new Uint32Array(gsab, 8);
  let ta2_float64 = new Float64Array(gsab, 8);
  let ta2_bigint64 = new BigInt64Array(gsab, 8);
  let ta2_int8 = new Int8Array(gsab, 8);
  assertEquals(8, GetLength(ta2_int8));
  assertEquals(1, GetLength(ta2_float64));
  assertEquals(2, GetLength(ta2_uint32));
  assertEquals(1, GetLength(ta2_bigint64));
  assertOptimized(GetLength);

  // Test GetLength after rab has been resized to a smaller size.
  rab.resize(5);
  assertEquals(5, GetLength(ta_int8));
  assertEquals(0, GetLength(ta_float64));
  assertEquals(1, GetLength(ta_uint32));
  assertEquals(0, GetLength(ta_bigint64));
  assertOptimized(GetLength);

  // Test GetLength after rab has been resized to a larger size.
  rab.resize(40);
  assertEquals(40, GetLength(ta_int8));
  assertEquals(5, GetLength(ta_float64));
  assertEquals(10, GetLength(ta_uint32));
  assertEquals(5, GetLength(ta_bigint64));
  assertOptimized(GetLength);

  // Test GetLength after gsab has been grown to a larger size.
  gsab.grow(25);
  assertEquals(17, GetLength(ta2_int8));
  assertEquals(2, GetLength(ta2_float64));
  assertEquals(4, GetLength(ta2_uint32));
  assertEquals(2, GetLength(ta2_bigint64));
  assertOptimized(GetLength);
})();

(function() {
  function GetLength_AB_RAB_GSAB_LengthTrackingWithOffset_Mixed(ta) { return ta.length; }
  const GetLength = GetLength_AB_RAB_GSAB_LengthTrackingWithOffset_Mixed;

  let ab = new ArrayBuffer(32);
  let rab = CreateResizableArrayBuffer(16, 40);
  let gsab = CreateGrowableSharedArrayBuffer(16, 40);

  let ta_ab_int32 = new Int32Array(ab, 8, 3);
  let ta_rab_int32 = new Int32Array(rab, 4);
  let ta_gsab_float64 = new Float64Array(gsab);
  let ta_gsab_bigint64 = new BigInt64Array(gsab, 0, 2);

  // Optimize GetLength with polymorphic feedback.
  %PrepareFunctionForOptimization(GetLength);
  assertEquals(3, GetLength(ta_ab_int32));
  assertEquals(3, GetLength(ta_rab_int32));
  assertEquals(2, GetLength(ta_gsab_float64));
  assertEquals(2, GetLength(ta_gsab_bigint64));
  %OptimizeFunctionOnNextCall(GetLength);
  assertEquals(3, GetLength(ta_ab_int32));
  assertEquals(3, GetLength(ta_rab_int32));
  assertEquals(2, GetLength(ta_gsab_float64));
  assertEquals(2, GetLength(ta_gsab_bigint64));
  assertOptimized(GetLength);

  // Test resizing and growing the underlying rab/gsab buffers.
  rab.resize(8);
  gsab.grow(36);
  assertEquals(3, GetLength(ta_ab_int32));
  assertEquals(1, GetLength(ta_rab_int32));
  assertEquals(4, GetLength(ta_gsab_float64));
  assertEquals(2, GetLength(ta_gsab_bigint64));
  assertOptimized(GetLength);

  // Construct additional TypedArrays with the same ElementsKind.
  let ta2_ab_bigint64 = new BigInt64Array(ab, 0, 1);
  let ta2_gsab_int32 = new Int32Array(gsab, 16);
  let ta2_rab_float64 = new Float64Array(rab, 8);
  let ta2_rab_int32 = new Int32Array(rab, 0, 1);
  assertEquals(1, GetLength(ta2_ab_bigint64));
  assertEquals(5, GetLength(ta2_gsab_int32));
  assertEquals(0, GetLength(ta2_rab_float64));
  assertEquals(1, GetLength(ta2_rab_int32));
  assertOptimized(GetLength);
})();

(function () {
    function GetLength_RAB_LengthTracking_Int8Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTracking_Int8Array;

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

(function () {
    function GetLength_RAB_LengthTracking_Uint32Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTracking_Uint32Array;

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

(function () {
    function GetLength_RAB_LengthTracking_Float64Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTracking_Float64Array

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

(function () {
    function GetLength_RAB_LengthTracking_BigInt64Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTracking_BigInt64Array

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



(function () {
    function GetLength_RAB_LengthTrackingWithOffset_Int8Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTrackingWithOffset_Int8Array;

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

(function () {
    function GetLength_RAB_LengthTrackingWithOffset_Uint32Array(ta) { return ta.length; }
const GetLength = GetLength_RAB_LengthTrackingWithOffset_Uint32Array;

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

(function () {
    function GetLength_RAB_LengthTrackingWithOffset_Float64Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTrackingWithOffset_Float64Array;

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

(function () {
    function GetLength_RAB_LengthTrackingWithOffset_BigInt64Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTrackingWithOffset_BigInt64Array;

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


(function () {
    function GetLength_RAB_FixedLength_Int8Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_FixedLength_Int8Array;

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

(function () {
    function GetLength_RAB_FixedLength_Uint32Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_FixedLength_Uint32Array;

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

(function () {
    function GetLength_RAB_FixedLength_Float64Array() { return ta.length; }
    const GetLength = GetLength_RAB_FixedLength_Float64Array;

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

(function () {
    function GetLength_RAB_FixedLength_BigInt64Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_FixedLength_BigInt64Array;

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


(function () {
    function GetLength_RAB_FixedLengthWithOffset_Int8Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_FixedLengthWithOffset_Int8Array;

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

(function () {
    function GetLength_RAB_FixedLengthWithOffset_Uint32Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_FixedLengthWithOffset_Uint32Array;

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

(function () {
    function GetLength_RAB_FixedLengthWithOffset_Float64Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_FixedLengthWithOffset_Float64Array;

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

(function () {
    function GetLength_RAB_FixedLengthWithOffset_BigInt64Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_FixedLengthWithOffset_BigInt64Array;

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


(function () {
    function GetLength_GSAB_LengthTracking_Int8Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_LengthTracking_Int8Array;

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

(function () {
    function GetLength_GSAB_LengthTracking_Uint32Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_LengthTracking_Uint32Array;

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

(function () {
    function GetLength_GSAB_LengthTracking_Float64Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_LengthTracking_Float64Array;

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

(function () {
    function GetLength_GSAB_LengthTracking_BigInt64Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_LengthTracking_BigInt64Array;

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


(function () {
    function GetLength_RAB_LengthTrackingWithOffset_Int8Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTrackingWithOffset_Int8Array;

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

(function () {
    function GetLength_RAB_LengthTrackingWithOffset_Uint32Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTrackingWithOffset_Uint32Array;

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

(function () {
    function GetLength_RAB_LengthTrackingWithOffset_Float64Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTrackingWithOffset_Float64Array;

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

(function () {
    function GetLength_RAB_LengthTrackingWithOffset_BigInt64Array(ta) { return ta.length; }
    const GetLength = GetLength_RAB_LengthTrackingWithOffset_BigInt64Array;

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


(function () {
    function GetLength_GSAB_FixedLength_Int8Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_FixedLength_Int8Array;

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

(function () {
    function GetLength_GSAB_FixedLength_Uint32Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_FixedLength_Uint32Array;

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

(function () {
    function GetLength_GSAB_FixedLength_Float64Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_FixedLength_Float64Array;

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

(function () {
    function GetLength_GSAB_FixedLength_BigInt64Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_FixedLength_BigInt64Array;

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

(function () {
    function GetLength_GSAB_FixedLengthWithOffset_Int8Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_FixedLengthWithOffset_Int8Array;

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

(function () {
    function GetLength_GSAB_FixedLengthWithOffset_Uint32Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_FixedLengthWithOffset_Uint32Array;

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

(function () {
    function GetLength_GSAB_FixedLengthWithOffset_Float64Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_FixedLengthWithOffset_Float64Array;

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

(function () {
    function GetLength_GSAB_FixedLengthWithOffset_BigInt64Array(ta) { return ta.length; }
    const GetLength = GetLength_GSAB_FixedLengthWithOffset_BigInt64Array;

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
