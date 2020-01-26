// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --validate-asm

function Module(stdlib, foreign, buffer) {
  "use asm";
  function foo() {}
  return {bar: foo};
}

var func = Module({}, {}, new ArrayBuffer(65536)).bar;
assertEquals("Module", Module.name);
assertEquals("foo", func.name);
assertEquals("function foo() {}", func.toString());

function imp() {}
function Module2(stdlib, imports) {
  "use asm";
  var imp = imports.imp;
  function foo() {}
  return {bar: foo};
}

var func2 = Module2({}, {imp: imp}).bar;
assertEquals("foo", func2.name);
assertEquals("function foo() {}", func2.toString());
