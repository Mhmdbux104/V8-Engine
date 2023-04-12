// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-wasm --wasm-new-wrapper --expose-gc

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

const kPossibleTypes = [kWasmI32, kWasmI64, kWasmF32, kWasmF64];

function getRandomInt(max) {
  return Math.floor(Math.random() * max);
}

function TypeString(type) {
  switch(type) {
    case kWasmI32:
      return "kWasmI32";
    case kWasmI64:
      return "kWasmI64";
    case kWasmF32:
      return "kWasmF32";
    case kWasmF64:
      return "kWasmF64";
  }
}

function ConvertFunctionName(to, from) {
  return TypeString(from) + 'To' + TypeString(to);
}

function ConvertOpcode(to, from) {
  switch(to) {
    case kWasmI32:
      switch(from) {
        case kWasmI32:
          return kExprNop;
        case kWasmI64:
          return kExprI32ConvertI64;
        case kWasmF32:
          return kExprI32SConvertF32;
        case kWasmF64:
          return kExprI32SConvertF64;
      }
    case kWasmI64:
      switch(from) {
        case kWasmI32:
          return kExprI64SConvertI32;
        case kWasmI64:
          return kExprNop;
        case kWasmF32:
          return kExprI64SConvertF32;
        case kWasmF64:
          return kExprI64SConvertF64;
      }
    case kWasmF32:
      switch(from) {
        case kWasmI32:
          return kExprF32SConvertI32;
        case kWasmI64:
          return kExprF32SConvertI64;
        case kWasmF32:
          return kExprNop;
        case kWasmF64:
          return kExprF32ConvertF64;
      }
    case kWasmF64:
      switch(from) {
        case kWasmI32:
          return kExprF64SConvertI32;
        case kWasmI64:
          return kExprF64SConvertI64;
        case kWasmF32:
          return kExprF64ConvertF32;
        case kWasmF64:
          return kExprNop;
      }
  }
  print("to: ", to);
  print("from: ", from);
  assertUnreachable();
}

function initializeConversion() {
  const convertBuilder = new WasmModuleBuilder();

  for (let i = 0; i < kPossibleTypes.length; ++i) {
    for (let j = 0; j < kPossibleTypes.length; ++j) {
      const from = kPossibleTypes[i];
      const to = kPossibleTypes[j];
      let sig = makeSig([from], [to]);

      convertBuilder.addFunction(ConvertFunctionName(to, from), sig)
          .addBody([kExprLocalGet, 0, ConvertOpcode(to, from)])
          .exportFunc();
    }
  }
  return convertBuilder.instantiate().exports;
}
const conversions = initializeConversion();

function GetParam(type, value) {
  switch (type) {
    case kWasmI32:
      return value | 0;
    case kWasmI64:
      return BigInt(value | 0);
    case kWasmF32:
      return value;
    case kWasmF64:
      return value;
  }
}

function test() {
  // Generate signature
  const kMaxParams = 20;
  const kMaxReturns = 10;
  const numParams = getRandomInt(kMaxParams) + 1;
  const numReturns = getRandomInt(kMaxReturns + 1);
  const params = [];
  const returns = [];
  const map = [];
  for (let i = 0; i < numParams; ++i) {
    params.push(kPossibleTypes[getRandomInt(kPossibleTypes.length)]);
  }
  for (let i = 0; i < numReturns; ++i) {
    returns.push(kPossibleTypes[getRandomInt(kPossibleTypes.length)]);
  }
  for (let i = 0; i < numReturns; ++i) {
    map.push(getRandomInt(numParams));
  }
  runTest(params, returns, map);
}

function runTest(params, returns, map) {
  let testcase = 'runTest([';
  testcase += TypeString(params[0]);
  for (let i = 1; i < params.length; ++i) {
    testcase += ', ' + TypeString(params[i]);
  }
  testcase += '], [';
  if (returns.length >= 0) {
    testcase += TypeString(returns[0]);
    for (let i = 1; i < returns.length; ++i) {
      testcase += ', ' + TypeString(returns[i]);
    }
  }
  testcase += '], [' + map + ']);';
  print(testcase);
  const sig = makeSig(params, returns);
  // Generate module
  const body = [];
  for (let i = 0; i < returns.length; ++i) {
    body.push(kExprLocalGet);
    body.push(map[i]);

    body.push(ConvertOpcode(returns[i], params[map[i]]));
  }

  const builder = new WasmModuleBuilder();
  builder.addFunction('main', sig).addBody(body).exportFunc();

  const instance = builder.instantiate();

  // Generate call
  const args = [];
  let nextVal = 0.5;
  for (let i = 0; i < params.length; ++i) {
    args.push(GetParam(params[i], nextVal++));
  }
  const result = instance.exports.main(...args);
  if (returns.length == 0) return;
  if (returns.length == 1) {
    const conversionFunction =
        conversions[ConvertFunctionName(returns[0], params[map[0]])];
    assertEquals(result, conversionFunction(args[map[0]]));
    return;
  }

  // Check result
  for (let i = 0; i < returns.length; ++i) {
    const conversionFunction =
        conversions[ConvertFunctionName(returns[i], params[map[i]])];
    assertEquals(result[i], conversionFunction(args[map[i]]));
  }
}

for (let i = 0; i < 100; ++i) {
  test();
}

const builder = new WasmModuleBuilder();
let sig = makeSig(
    [
      kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmF64,
      kWasmF64, kWasmF64, kWasmF64, kWasmF64, kWasmF64
    ],
    [kWasmI32]);
let fsig = makeSig(
    [
      kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmF64,
      kWasmF64, kWasmF64, kWasmF64, kWasmF64, kWasmF64
    ],
    [kWasmF64]);
let intSig = makeSig(
    [
      kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32,
      kWasmI32, kWasmI32, kWasmI32, kWasmI32
    ],
    [kWasmI32]);

let smallIntSig = makeSig(
    [
      kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32,
      kWasmI32
    ],
    [kWasmI32]);

let smallFloat32Sig = makeSig(
    [
      kWasmF32, kWasmF32, kWasmF32, kWasmF32, kWasmF32, kWasmF32,
      kWasmF32, kWasmF32
    ],
    [kWasmF32]);

let smallI64Sig = makeSig(
    [
      kWasmI64, kWasmI64, kWasmI64, kWasmI64, kWasmI64, kWasmI64,
      kWasmI64, kWasmI64
    ],
    [kWasmI64]);

let mixedSig = makeSig(
    [
      kWasmI32, kWasmF64, kWasmI32, kWasmF64, kWasmI32, kWasmI32,
      kWasmI32, kWasmI32, kWasmF64, kWasmI32, kWasmF64, kWasmF64,
      kWasmF64, kWasmF64, kWasmF64
    ],
    [kWasmI32]);

let mixedSig32 = makeSig(
    [
      kWasmI32, kWasmF32, kWasmI32, kWasmF32, kWasmI32, kWasmI32,
      kWasmI32, kWasmI32, kWasmF32, kWasmI32, kWasmF32, kWasmF32,
      kWasmF32, kWasmF32, kWasmF32
    ],
    [kWasmI32]);

let mixedSigf2 = makeSig(
    [
      kWasmI32, kWasmF32, kWasmI32, kWasmF32, kWasmI32, kWasmI32,
      kWasmI32, kWasmI32, kWasmF32, kWasmI32, kWasmF32, kWasmF32,
      kWasmF32, kWasmF32, kWasmF32
    ],
    [kWasmF32]);

let badSig = makeSig(
    [
      kWasmI32, kWasmI32, kWasmI32, kWasmF64, kWasmF64, kWasmF64, kWasmF64, kWasmF64, kWasmF64,
      kWasmI32, kWasmF64, kWasmI32
    ],
    [kWasmI32]);

let badF32Sig = makeSig(
    [
      kWasmF64, kWasmF64, kWasmF64, kWasmF64, kWasmF64, kWasmF64,
      kWasmF32, kWasmF64, kWasmF32
    ],
    [kWasmF32]);
let multiIntSig = makeSig(
    [
      kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32,
      kWasmI32
    ],
    [kWasmI32, kWasmI32, kWasmI32, kWasmI32, kWasmI32,
      kWasmI32]);

builder.addFunction('l1', badF32Sig).addBody([kExprLocalGet, 6]).exportFunc();
builder.addFunction('l2', badF32Sig).addBody([kExprLocalGet, 8]).exportFunc();

builder.addFunction('e1', badSig).addBody([kExprLocalGet, 0]).exportFunc();
builder.addFunction('e2', badSig).addBody([kExprLocalGet, 1]).exportFunc();
builder.addFunction('e3', badSig).addBody([kExprLocalGet, 2]).exportFunc();
builder.addFunction('e4', badSig).addBody([kExprLocalGet, 9]).exportFunc();
builder.addFunction('e5', badSig).addBody([kExprLocalGet, 11]).exportFunc();

builder.addFunction('f1', intSig).addBody([kExprLocalGet, 0]).exportFunc();
builder.addFunction('f2', intSig).addBody([kExprLocalGet, 1]).exportFunc();
builder.addFunction('f3', intSig).addBody([kExprLocalGet, 2]).exportFunc();
builder.addFunction('f4', intSig).addBody([kExprLocalGet, 3]).exportFunc();
builder.addFunction('f5', intSig).addBody([kExprLocalGet, 4]).exportFunc();
builder.addFunction('f6', fsig).addBody([kExprLocalGet, 5]).exportFunc();
builder.addFunction('f7', fsig).addBody([kExprLocalGet, 6]).exportFunc();

builder.addFunction('f8', fsig).addBody([kExprLocalGet, 7]).exportFunc();
builder.addFunction('f9', fsig).addBody([kExprLocalGet, 8]).exportFunc();
builder.addFunction('f10', fsig).addBody([kExprLocalGet, 9]).exportFunc();
builder.addFunction('f11', fsig).addBody([kExprLocalGet, 10]).exportFunc();

builder.addFunction('fa', intSig).addBody([kExprLocalGet, 5]).exportFunc();
builder.addFunction('fb', intSig).addBody([kExprLocalGet, 6]).exportFunc();
builder.addFunction('fc', intSig).addBody([kExprLocalGet, 7]).exportFunc();
builder.addFunction('fd', intSig).addBody([kExprLocalGet, 8]).exportFunc();
builder.addFunction('fe', intSig).addBody([kExprLocalGet, 9]).exportFunc();

builder.addFunction('ff', mixedSig).addBody([kExprLocalGet, 0]).exportFunc();
builder.addFunction('fg', mixedSig).addBody([kExprLocalGet, 1, kExprI32SConvertF64]).exportFunc();
builder.addFunction('fh', mixedSig).addBody([kExprLocalGet, 2]).exportFunc();
builder.addFunction('fi', mixedSig).addBody([kExprLocalGet, 3, kExprI32SConvertF64]).exportFunc();
builder.addFunction('fj', mixedSig).addBody([kExprLocalGet, 4]).exportFunc();
builder.addFunction('fk', mixedSig).addBody([kExprLocalGet, 5]).exportFunc();
builder.addFunction('fl', mixedSig).addBody([kExprLocalGet, 6]).exportFunc();
builder.addFunction('fm', mixedSig).addBody([kExprLocalGet, 7]).exportFunc();
builder.addFunction('fn', mixedSig).addBody([kExprLocalGet, 8, kExprI32SConvertF64]).exportFunc();
builder.addFunction('fo', mixedSig).addBody([kExprLocalGet, 9]).exportFunc();
builder.addFunction('fp', mixedSig).addBody([kExprLocalGet, 10, kExprI32SConvertF64]).exportFunc();
builder.addFunction('fq', mixedSig).addBody([kExprLocalGet, 11, kExprI32SConvertF64]).exportFunc();
builder.addFunction('fr', mixedSig).addBody([kExprLocalGet, 12, kExprI32SConvertF64]).exportFunc();
builder.addFunction('fs', mixedSig).addBody([kExprLocalGet, 13, kExprI32SConvertF64]).exportFunc();
builder.addFunction('ft', mixedSig).addBody([kExprLocalGet, 14, kExprI32SConvertF64]).exportFunc();

builder.addFunction('gff', mixedSig32).addBody([kExprLocalGet, 0]).exportFunc();
builder.addFunction('gfg', mixedSigf2).addBody([kExprLocalGet, 1]).exportFunc();
builder.addFunction('gfh', mixedSig32).addBody([kExprLocalGet, 2]).exportFunc();
builder.addFunction('gfi', mixedSigf2).addBody([kExprLocalGet, 3]).exportFunc();
builder.addFunction('gfj', mixedSig32).addBody([kExprLocalGet, 4]).exportFunc();
builder.addFunction('gfk', mixedSig32).addBody([kExprLocalGet, 5]).exportFunc();
builder.addFunction('gfl', mixedSig32).addBody([kExprLocalGet, 6]).exportFunc();
builder.addFunction('gfm', mixedSig32).addBody([kExprLocalGet, 7]).exportFunc();
builder.addFunction('gfn', mixedSigf2).addBody([kExprLocalGet, 8]).exportFunc();
builder.addFunction('gfo', mixedSig32).addBody([kExprLocalGet, 9]).exportFunc();
builder.addFunction('gfp', mixedSigf2).addBody([kExprLocalGet, 10]).exportFunc();
builder.addFunction('gfq', mixedSigf2).addBody([kExprLocalGet, 11]).exportFunc();
builder.addFunction('gfr', mixedSigf2).addBody([kExprLocalGet, 12]).exportFunc();
builder.addFunction('gfs', mixedSigf2).addBody([kExprLocalGet, 13]).exportFunc();
builder.addFunction('gft', mixedSigf2).addBody([kExprLocalGet, 14]).exportFunc();

builder.addFunction('f21', smallIntSig).addBody([kExprLocalGet, 0]).exportFunc();
builder.addFunction('f22', smallIntSig).addBody([kExprLocalGet, 1]).exportFunc();
builder.addFunction('f23', smallIntSig).addBody([kExprLocalGet, 2]).exportFunc();
builder.addFunction('f24', smallIntSig).addBody([kExprLocalGet, 3]).exportFunc();
builder.addFunction('f25', smallIntSig).addBody([kExprLocalGet, 4]).exportFunc();
builder.addFunction('f26', smallIntSig).addBody([kExprLocalGet, 5]).exportFunc();
builder.addFunction('f27', smallIntSig).addBody([kExprLocalGet, 6]).exportFunc();

builder.addFunction('g21', smallFloat32Sig).addBody([kExprLocalGet, 0]).exportFunc();
builder.addFunction('g22', smallFloat32Sig).addBody([kExprLocalGet, 1]).exportFunc();
builder.addFunction('g23', smallFloat32Sig).addBody([kExprLocalGet, 2]).exportFunc();
builder.addFunction('g24', smallFloat32Sig).addBody([kExprLocalGet, 3]).exportFunc();
builder.addFunction('g25', smallFloat32Sig).addBody([kExprLocalGet, 4]).exportFunc();
builder.addFunction('g26', smallFloat32Sig).addBody([kExprLocalGet, 5]).exportFunc();
builder.addFunction('g27', smallFloat32Sig).addBody([kExprLocalGet, 6]).exportFunc();
builder.addFunction('g28', smallFloat32Sig).addBody([kExprLocalGet, 7]).exportFunc();

builder.addFunction('h21', smallI64Sig).addBody([kExprLocalGet, 0]).exportFunc();
builder.addFunction('h22', smallI64Sig).addBody([kExprLocalGet, 1]).exportFunc();
builder.addFunction('h23', smallI64Sig).addBody([kExprLocalGet, 2]).exportFunc();
builder.addFunction('h24', smallI64Sig).addBody([kExprLocalGet, 3]).exportFunc();
builder.addFunction('h25', smallI64Sig).addBody([kExprLocalGet, 4]).exportFunc();
builder.addFunction('h26', smallI64Sig).addBody([kExprLocalGet, 5]).exportFunc();
builder.addFunction('h27', smallI64Sig).addBody([kExprLocalGet, 6]).exportFunc();
builder.addFunction('h28', smallI64Sig).addBody([kExprLocalGet, 7]).exportFunc();

builder.addFunction('f28', multiIntSig)
    .addBody([
      kExprLocalGet, 3, kExprLocalGet, 1, kExprLocalGet, 5, kExprLocalGet, 0,
      kExprLocalGet, 2, kExprLocalGet, 4
    ])
    .exportFunc();

const instance = builder.instantiate();

// console.log(instance.exports.f1(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, {valueOf: () => {gc(); return 9}}, -10, 11.0));
// console.log(instance.exports.f2(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.f3(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.f4(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.f5(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.fa(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.fb(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.fc(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.fd(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.fe(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
//
// console.log(instance.exports.f6(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.f7(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, "7.3", -8.7, 9, -10, 11.0));
// console.log(instance.exports.f8(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.f9(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.f10(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
// console.log(instance.exports.f11(1, {valueOf: () => 2}, 3.0, 4, 5, 6.2, 7, -8.7, 9, -10, 11.0));
//
// console.log(instance.exports.ff( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fg( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fh( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fi( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fj( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fk( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fl( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fm( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fn( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fo( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fp( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fq( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fr( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.fs( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
// console.log(instance.exports.ft( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14, -15));
//
// console.log(instance.exports.f21( -1, -2, -3, -4, -5, -6, -7));
// console.log(instance.exports.f22( -1, -2, -3, -4, -5, -6, -7));
// console.log(instance.exports.f23( -1, -2, -3, -4, -5, -6, -7));
// console.log(instance.exports.f24( -1, -2, -3, -4, -5, -6, -7));
// console.log(instance.exports.f25( -1, -2, -3, -4, -5, -6, -7));
// console.log(instance.exports.f26( -1, -2, -3, -4, -5, -6, -7));
// console.log(instance.exports.f27( -1, -2, -3, -4, -5, -6, -7));
//
// console.log(instance.exports.gff( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfg( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfh( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfi( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfj( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfk( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfl( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfm( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfn( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfo( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfp( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfq( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfr( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gfs( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
// console.log(instance.exports.gft( -1.5, -2.5, -3.5, -4.5, -5.5, -6.5, -7.5, -8.5, -9.5, -10.5, -11.5, -12.5, -13.5, -14.5, -15.5));
//
// console.log(instance.exports.g21( -1, -2, -3, -4, -5, -6, -7, -7.5));
// console.log(instance.exports.g22( -1, -2, -3, -4, -5, -6, -7, -7.5));
// console.log(instance.exports.g23( -1, -2, -3, -4, -5, -6, -7, -7.5));
// console.log(instance.exports.g24( -1, -2, -3, -4, -5, -6, -7, -7.5));
// console.log(instance.exports.g25( -1, -2, -3, -4, -5, -6, -7, -7.5));
// console.log(instance.exports.g26( -1, -2, -3, -4, -5, -6, -7, -7.5));
// console.log(instance.exports.g27( -1, -2, -3, -4, -5, -6, -7, -7.5));
// console.log(instance.exports.g28( -1, -2, -3, -4, -5, -6, -7, -7.5));
//
// console.log(instance.exports.h21( -1n, -2n, -3n, -4n, -5n, -6n, -7n, -8n));
// console.log(instance.exports.h22( -1n, -2n, -3n, -4n, -5n, -6n, -7n, -8n));
// console.log(instance.exports.h23( -1n, -2n, -3n, -4n, -5n, -6n, -7n, -8n));
// console.log(instance.exports.h24( -1n, -2n, -3n, -4n, -5n, -6n, -7n, -8n));
// console.log(instance.exports.h25( -1n, -2n, -3n, -4n, -5n, -6n, -7n, -8n));
// console.log(instance.exports.h26( -1n, -2n, -3n, -4n, -5n, -6n, -7n, -8n));
// console.log(instance.exports.h27( -1n, -2n, -3n, -4n, -5n, -6n, -7n, -8n));
// console.log(instance.exports.h28( -1n, -2n, -3n, -4n, -5n, -6n, -7n, -8n));
//
// console.log(instance.exports.e1( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12));
// console.log(instance.exports.e2( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12));
// console.log(instance.exports.e3( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12));
// console.log(instance.exports.e4( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12));
// console.log(instance.exports.e5( -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11.3, -12));
//
// console.log(instance.exports.l1( -1, -2, -3, -4, -5, -6, -7, -8, -9));
// console.log(instance.exports.l2( -1, -2, -3, -4, -5, -6, -7, -8.3, -9));
// console.log(instance.exports.f28( -1, {valueOf: () => {gc(); return 2}}, -3, -4, {valueOf: () => {gc(); return 5}}, -6, -7));
