// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbo-inline-js-wasm-calls

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

// This is a copy of Emscripten-generated code.
//
// Wraps a JS function as a wasm function with a given signature.
function convertJsFunctionToWasm(func, sig) {
  // Constructs a minimal wasm module importing the JS function and re-exporting
  // it.

  // The module is static, with the exception of the type section, which is
  // generated based on the signature passed in.
  var typeSection = [
    0x01, // id: section,
    0x00, // length: 0 (placeholder)
    0x01, // count: 1
    0x60, // form: func
  ];
  var sigRet = sig.slice(0, 1);
  var sigParam = sig.slice(1);
  var typeCodes = {
    'i': 0x7f, // i32
    'j': 0x7e, // i64
    'f': 0x7d, // f32
    'd': 0x7c, // f64
  };

  // Parameters, length + signatures
  typeSection.push(sigParam.length);
  for (var i = 0; i < sigParam.length; ++i) {
    typeSection.push(typeCodes[sigParam[i]]);
  }

  // Return values, length + signatures
  // With no multi-return in MVP, either 0 (void) or 1 (anything else)
  if (sigRet == 'v') {
    typeSection.push(0x00);
  } else {
    typeSection = typeSection.concat([0x01, typeCodes[sigRet]]);
  }

  // Write the overall length of the type section back into the section header
  // (excepting the 2 bytes for the section id and length)
  typeSection[1] = typeSection.length - 2;

  // Rest of the module is static
  var bytes = new Uint8Array([
    0x00, 0x61, 0x73, 0x6d, // magic ("\0asm")
    0x01, 0x00, 0x00, 0x00, // version: 1
  ].concat(typeSection, [
    0x02, 0x07, // import section
      // (import "e" "f" (func 0 (type 0)))
      0x01, 0x01, 0x65, 0x01, 0x66, 0x00, 0x00,
    0x07, 0x05, // export section
      // (export "f" (func 0 (type 0)))
      0x01, 0x01, 0x66, 0x00, 0x00,
  ]));

   // We can compile this wasm module synchronously because it is very small.
  // This accepts an import (at "e.f"), that it reroutes to an export (at "f")
  var module = new WebAssembly.Module(bytes);
  var instance = new WebAssembly.Instance(module, {
    'e': {
      'f': func
    }
  });
  var wrappedFunc = instance.exports['f'];
  return wrappedFunc;
}

// Instantiate a test module with an exported function table.
const builder = new WasmModuleBuilder();
let table = builder.addTable(kWasmAnyFunc, 1, 1);
table.exportAs("__indirect_function_table");
builder.addMemory(16, 32, false, true);
builder.addType(makeSig([kWasmI32, kWasmI32], [kWasmI32]));
builder.addFunction(undefined, 0 /* sig */)
  .addBodyWithEnd([
    kExprLocalGet, 0x00,  // local.get
    kExprLocalGet, 0x01,  // local.get
    kExprI32Mul,
    kExprEnd]);
builder.addExport('mul_i32', 0);
let instance = builder.instantiate();

// Stores into the exported table a reference to a JS function imported and
// exported by a different module.
let wasmTable = instance.exports['__indirect_function_table'];
wasmTable.set(0, convertJsFunctionToWasm(function(a1, a2) {
  return a1 + a2;
}, "iii"));

// Invoke the function loading it from the table
function invoke_iii(index, a1, a2) {
  return wasmTable.get(index)(a1, a2);
}

%PrepareFunctionForOptimization(invoke_iii);
invoke_iii(0, 1, 2);
%OptimizeFunctionOnNextCall(invoke_iii);
invoke_iii(0, 1, 2);
