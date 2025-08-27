// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbolev --no-maglev --turbolev-inline-js-wasm-wrappers
// Flags: --allow-natives-syntax --trace-deopt

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');
d8.file.execute('test/mjsunit/mjsunit.js');
d8.file.execute('test/message/js-wasm-wrapper-inlining-lazy-deopt.inlined');
