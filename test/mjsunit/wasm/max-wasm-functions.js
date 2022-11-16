// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --max-wasm-functions=1000100

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

const buffer =
    readbuffer('test/mjsunit/wasm/module-with-1000010-functions.wasm');
const module = new WebAssembly.Module(buffer);
