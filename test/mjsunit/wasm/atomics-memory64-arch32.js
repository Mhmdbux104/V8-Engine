// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-memory64 --allow-natives-syntax --harmony-sharedarraybuffer

this.TEST_ATOMICS_MEMORY64_ARCH32 = true;

d8.file.execute("test/mjsunit/wasm/atomics-memory64.js");
