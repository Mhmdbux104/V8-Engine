// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt

// Intended to test bug [882233] on TF inlined (js-call-reducer) path.

function shift_array() {
  let array = [];
  Object.defineProperty(array, 'length', {writable : false});
  assertThrows(() => array.shift());
}

shift_array();
shift_array();
%OptimizeFunctionOnNextCall(shift_array);
shift_array();
assertOptimized(shift_array);


function shift_object() {
  let object = { length: 0 };
  Object.defineProperty(object, 'length', {writable : false});
  assertThrows(() => object.shift());
}

shift_object();
shift_object();
%OptimizeFunctionOnNextCall(shift_object);
shift_object();
assertOptimized(shift_object);
