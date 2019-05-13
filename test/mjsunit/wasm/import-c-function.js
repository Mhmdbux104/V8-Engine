// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-wasm

load("test/mjsunit/wasm/wasm-module-builder.js");

function testCallImport(func, check) {
  var builder = new WasmModuleBuilder();

  var main_index = builder.addType(kSig_d_idd);
  var func_index = builder.addType(kSig_d_dd);
  builder.addImport("host", "func", func_index);
  builder.addFunction("main", main_index)
    .addBody([
        kExprLoop, kWasmStmt,                   // while
          kExprGetLocal, 0,                     // -
          kExprIf, kWasmStmt,                   // if <param0> != 0
            kExprGetLocal, 1,            // call import
            kExprGetLocal, 2,
            kExprCallFunction, 0,
            kExprDrop,
            // Decrease loop variable.
            kExprGetLocal, 0,                   // -
            kExprI32Const, 1,                   // -
            kExprI32Sub,                        // -
            kExprSetLocal, 0,                   // decrease <param0>
            kExprBr, 1,                         // continue
          kExprEnd,                             // end if
        kExprEnd,
        kExprGetLocal, 1,            // call import
        kExprGetLocal, 2,
        kExprCallFunction, 0])                              // end loop
    .exportAs("main");


  var main = builder.instantiate({host: {func: func}}).exports.main;

  var a = 22.5, b = 10.5;
  let start = Date.now();
  var r = main(10000000, a, b);
  let end = Date.now();
  console.log("elapsed time: ", end - start);
  check(r, a, b);
}

var global = (function() { return this; })();
var params = [-99, -99, -99, -99];
var was_called = false;
var length = -1;

function FOREIGN_SUB(a, b) {
  // print("FOREIGN_SUB(" + a + ", " + b + ")");
  // was_called = true;
  // params[0] = this;
  // params[1] = a;
  // params[2] = b;
  return a + b; //Math.min(a, b);
}

function check_FOREIGN_SUB(r, a, b) {
    assertEquals(a + b, r); //Math.min(a, b), r);
    // assertTrue(was_called);
    // assertEquals(global, params[0]);  // sloppy mode
    // assertEquals(a, params[1]);
    // assertEquals(b, params[2]);
    // was_called = false;
}

testCallImport(FOREIGN_SUB, check_FOREIGN_SUB);
