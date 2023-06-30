// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-rab-gsab

const rab = new ArrayBuffer(1, {maxByteLength: 2});
const ta = new Int8Array(rab, 0, 1);
function ctor() {
  return ta;
}
ctor[Symbol.species] = ctor;
ta.constructor = ctor;
assertThrows(() => { ta.map(_ => rab.resize(0)); });
