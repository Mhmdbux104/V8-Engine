// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-gc

load("test/mjsunit/wasm/wasm-module-builder.js");

(function Test1() {
  var exporting_instance = (function () {
    var builder = new WasmModuleBuilder();

    var sig_index = builder.addType(kSig_i_ii);
    var wrong_sig_index = builder.addType(kSig_i_i);

    var addition_index = builder.addFunction("addition", sig_index)
      .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprI32Add])
      .exportFunc();

    builder.addFunction("i31_ref", makeSig([], [kWasmI31Ref]))
      .addBody([kExprI32Const, 42, kGCPrefix, kExprI31New])
      .exportFunc();

    var global = builder.addGlobal(wasmRefType(sig_index), false);
    global.function_index = addition_index;
    global.exportAs("global");
    builder.addGlobal(wasmOptRefType(wrong_sig_index), false)
      .exportAs("mistyped_global");

    return builder.instantiate({});
  })();

  // Mistyped imported global.
  assertThrows(
    () => {
      var builder = new WasmModuleBuilder();
      var sig_index = builder.addType(kSig_i_ii);
      builder.addImportedGlobal("imports", "global", wasmOptRefType(sig_index),
                                false);
      builder.instantiate(
        {imports: { global: exporting_instance.exports.mistyped_global }})},
    WebAssembly.LinkError,
    /imported global does not match the expected type/
  );

  // Mistyped imported global due to cross-module typechecking.
  assertThrows(
    () => {
      var builder = new WasmModuleBuilder();
      var sig_index = builder.addType(kSig_i_i);
      builder.addImportedGlobal("imports", "global", wasmOptRefType(sig_index),
                                false);
      builder.instantiate(
        {imports: { global: exporting_instance.exports.global }})},
    WebAssembly.LinkError,
    /imported global does not match the expected type/
  );

  // Non-function imported into function-typed global.
  assertThrows(
    () => {
      var builder = new WasmModuleBuilder();
      var sig_index = builder.addType(kSig_i_ii);
      builder.addImportedGlobal("imports", "global", wasmOptRefType(sig_index),
                                false);
      builder.instantiate(
        {imports: { global: 42 }})},
    WebAssembly.LinkError,
    /function-typed object must be null \(if nullable\) or an exported function/
  );

  // Mistyped function import.
  assertThrows(
    () => {
      var builder = new WasmModuleBuilder();
      var sig_index = builder.addType(kSig_i_i);
      builder.addImportedGlobal("imports", "global", wasmRefType(sig_index),
                                false);
      builder.instantiate(
        {imports: { global: exporting_instance.exports.addition }})},
    WebAssembly.LinkError,
    /exported function object must be a subtype of the global's formal type/
  );

  // Mistyped i31ref import.
  assertThrows(
    () => {
      var builder = new WasmModuleBuilder();
      builder.addImportedGlobal("imports", "global", kWasmI31Ref, false);
      builder.instantiate( {imports: { global: {} }} )},
    WebAssembly.LinkError,
    /i31-typed object must be null \(if nullable\) or an i31 reference/
  );

  var instance = (function () {
    var builder = new WasmModuleBuilder();

    var sig_index = builder.addType(kSig_i_ii);

    builder.addImportedGlobal("imports", "global", wasmOptRefType(sig_index),
                              false);

    var imported_i31_1 = builder.addImportedGlobal("imports", "imported_i31_1",
                                                   kWasmI31Ref, false);
    var imported_i31_2 = builder.addImportedGlobal("imports", "imported_i31_2",
                                                   kWasmI31Ref, false);

    builder.addFunction("test_import", kSig_i_ii)
      .addBody([kExprLocalGet, 0, kExprLocalGet, 1, kExprGlobalGet, 0,
                kExprCallRef])
      .exportFunc();

    builder.addExportOfKind('reexported_i31_1', kExternalGlobal,
                            imported_i31_1);
    builder.addExportOfKind('reexported_i31_2', kExternalGlobal,
                            imported_i31_2);

    return builder.instantiate({imports: {
      global: exporting_instance.exports.global,
      imported_i31_1: exporting_instance.exports.i31_ref(),
      imported_i31_2: 52
    }});
  })();

  // This module is valid.
  assertFalse(instance === undefined);
  assertFalse(instance === null);
  assertFalse(instance === 0);

  // The correct function reference has been passed.
  assertEquals(66, instance.exports.test_import(42, 24));
  // The correct i31 has been passed.
  assertEquals(42, exporting_instance.exports.i31_ref());
  assertEquals(42, instance.exports.reexported_i31_1.value);
  assertEquals(52, instance.exports.reexported_i31_2.value);
})();
