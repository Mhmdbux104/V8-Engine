// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Overwriting the constructor of a typed array instance using accessor updates
// the protector

var typedArrayConstructors = [
  Uint8Array,
  Int8Array,
  Uint16Array,
  Int16Array,
  Uint32Array,
  Int32Array,
  Uint8ClampedArray,
  Float32Array,
  Float64Array
];

for (let constructor of typedArrayConstructors) {
  %ResetSpeciesProtector();
  let x = new constructor();

  assertEquals(constructor, x.slice().constructor);
  assertEquals(constructor, x.map(()=>{}).constructor);

  class MyTypedArray extends constructor { }

  assertTrue(%SpeciesProtector());
  Object.defineProperty(x, 'constructor', {get() { return MyTypedArray; }});
  assertFalse(%SpeciesProtector());

  assertEquals(MyTypedArray, x.slice().constructor);
  assertEquals(MyTypedArray, x.map(()=>{}).constructor);
}
