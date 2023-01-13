// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --noexperimental-wasm-gc --allow-natives-syntax

load("test/mjsunit/wasm/wasm-module-builder.js");

function instantiateModuleWithGC() {
  // Build a WebAssembly module which uses threads-features.
  const builder = new WasmModuleBuilder();
  const shared = true;
  builder.addFunction('main', makeSig([], [kWasmAnyRef]))
      .addBody([
        kExprI32Const, 42,
        kGCPrefix, kExprI31New,
      ])
      .exportFunc();

  return builder.instantiate();
}

// Due to --noexperimental-wasm-gc GC is disabled.
assertThrows(instantiateModuleWithGC, WebAssembly.CompileError);
// Disable WebAssembly GC explicitly.
%SetWasmGCEnabled(false);
assertThrows(instantiateModuleWithGC, WebAssembly.CompileError);
// Enable WebAssembly GC explicitly.
%SetWasmGCEnabled(true);
assertEquals(42, instantiateModuleWithGC().exports.main());
