// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab

const m = new WebAssembly.Memory({
    initial: 128
});
m.buffer.maxByteLength;
