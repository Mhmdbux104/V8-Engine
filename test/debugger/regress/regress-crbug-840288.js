// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

load("test/mjsunit/wasm/wasm-constants.js");
load("test/mjsunit/wasm/wasm-module-builder.js");

Debug = debug.Debug

function listener(event, exec_state, event_data, data) {
  if (event == Debug.DebugEvent.AfterCompile) {
    // The result doesn't matter, just don't crash.
    console.log(event_data.script().source());
  }
};

// Add the debug event listener.
Debug.setListener(listener);

var builder = new WasmModuleBuilder();
builder.addFunction('main', kSig_v_v).addBody([]).exportFunc();
WebAssembly.compile(builder.toBuffer());

Debug.setListener(null);
