// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-rab-gsab

const gsab = new SharedArrayBuffer(4, {
    maxByteLength: 8
});
const ta = new Int8Array(gsab);

Object.defineProperty(ta, undefined, {
    get: function () {}
});
Object.defineProperty(ta, undefined, {
    get: function () {}
});
