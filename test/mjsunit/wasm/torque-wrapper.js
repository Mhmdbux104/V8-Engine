// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-wasm --wasm-new-wrapper --expose-gc

d8.file.execute("test/mjsunit/wasm/wasm-module-builder.js");

let kSig_r_i = makeSig([kWasmI32], [kWasmExternRef]);
const kPossibleTypes = [kWasmI32, kWasmI64, kWasmF32, kWasmF64, kWasmExternRef];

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
    case kWasmExternRef:
      return "kWasmExternRef";
  }
}

function ConvertFunctionName(to, from) {
  return TypeString(from) + 'To' + TypeString(to);
}

const itooIndex = 0;
const otoiIndex = 1;

function ConvertOpcode(to, from) {

  if (from == kWasmExternRef) {
    if (to == kWasmExternRef) {
      return [kExprNop];
    }
    return [kExprCallFunction, otoiIndex, ...ConvertOpcode(to, kWasmI32)];
  }
  switch(to) {
    case kWasmI32:
      switch(from) {
        case kWasmI32:
          return [kExprNop];
        case kWasmI64:
          return [kExprI32ConvertI64];
        case kWasmF32:
          return [kExprI32SConvertF32];
        case kWasmF64:
          return [kExprI32SConvertF64];
      }
    case kWasmI64:
      switch(from) {
        case kWasmI32:
          return [kExprI64SConvertI32];
        case kWasmI64:
          return [kExprNop];
        case kWasmF32:
          return [kExprI64SConvertF32];
        case kWasmF64:
          return [kExprI64SConvertF64];
      }
    case kWasmF32:
      switch(from) {
        case kWasmI32:
          return [kExprF32SConvertI32];
        case kWasmI64:
          return [kExprF32SConvertI64];
        case kWasmF32:
          return [kExprNop];
        case kWasmF64:
          return [kExprF32ConvertF64];
      }
    case kWasmF64:
      switch(from) {
        case kWasmI32:
          return [kExprF64SConvertI32];
        case kWasmI64:
          return [kExprF64SConvertI64];
        case kWasmF32:
          return [kExprF64ConvertF32];
        case kWasmF64:
          return [kExprNop];
      }
    case kWasmExternRef:
      return [...ConvertOpcode(kWasmI32, from), kExprCallFunction, itooIndex];
  }
}

function itoo(val) {
  if (val == 0) return null;
  return {value: val};
}

function otoi(val) {
  if (val == null) return 0;
  return val.value;
}

function initializeConversion() {
  const convertBuilder = new WasmModuleBuilder();

  let index = convertBuilder.addImport("imp", "itoo", kSig_r_i);
  assertEquals(index, itooIndex);
  index = convertBuilder.addImport("imp", "otoi", kSig_i_r);
  assertEquals(index, otoiIndex);

  for (let i = 0; i < kPossibleTypes.length; ++i) {
    for (let j = 0; j < kPossibleTypes.length; ++j) {
      const from = kPossibleTypes[i];
      const to = kPossibleTypes[j];
      let sig = makeSig([from], [to]);

      convertBuilder.addFunction(ConvertFunctionName(to, from), sig)
          .addBody([kExprLocalGet, 0, ...ConvertOpcode(to, from)])
          .exportFunc();
    }
  }
  return convertBuilder.instantiate({imp: {itoo: itoo, otoi: otoi}}).exports;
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
    case kWasmExternRef:
      return itoo(value | 0);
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
  for (let i = 0; i < map.length; ++i) {
    map[i] = map[i] % params.length;
  }
  while (map.length < returns.length) {
    map.push(0);
  }
  let testcase = 'runTest([';
  if (params.length > 0) {
    testcase += TypeString(params[0]);
  }
  for (let i = 1; i < params.length; ++i) {
    testcase += ', ' + TypeString(params[i]);
  }
  testcase += '], [';
  if (returns.length > 0) {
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

    body.push(...ConvertOpcode(returns[i], params[map[i]]));
  }

  const builder = new WasmModuleBuilder();

  let index = builder.addImport("imp", "itoo", kSig_r_i);
  assertEquals(index, itooIndex);
  index = builder.addImport("imp", "otoi", kSig_i_r);
  assertEquals(index, otoiIndex);

  builder.addFunction('main', sig).addBody(body).exportFunc();

  const instance = builder.instantiate({imp: {itoo: itoo, otoi: otoi}});

  // Generate call
  const args = [];
  let nextVal = 1.5;
  for (let i = 0; i < params.length; ++i) {
    args.push(GetParam(params[i], nextVal++));
  }
  const result = instance.exports.main(...args);
  if (returns.length == 0) {
    assertEquals(result, undefined);
    return;
  }
  if (returns.length == 1) {
    const conversionFunction =
        conversions[ConvertFunctionName(returns[0], params[map[0]])];
    assertEquals(conversionFunction(args[map[0]]), result);
    return;
  }

  // Check result
  for (let i = 0; i < returns.length; ++i) {
    const conversionFunction =
        conversions[ConvertFunctionName(returns[i], params[map[i]])];
    assertEquals(conversionFunction(args[map[i]]), result[i]);
  }
}

for (let i = 0; i < 10000; ++i) {
  test();
}
