// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Overwriting the prototype of a typed array instance does not update species
// protector, but it causes to avoid the fast path of species create since it
// does not have an initial typed array prototype.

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
  let x = new constructor();

  assertEquals(constructor, x.slice().constructor);
  assertEquals(constructor, x.map(()=>{}).constructor);

  class MyTypedArray extends constructor { }

  assertTrue(%SpeciesProtector());
  x.__proto__ = MyTypedArray.prototype;
  assertTrue(%SpeciesProtector());

  assertEquals(MyTypedArray, x.slice().constructor);
  assertEquals(MyTypedArray, x.map(()=>{}).constructor);
}
