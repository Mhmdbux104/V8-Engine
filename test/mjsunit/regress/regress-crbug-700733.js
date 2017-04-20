// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --verify-heap --expose-gc

var tmp;
function f(arrs) {
  for (var i = 0; i < arrs.length; i++) {
    var arr = arrs[i];
    tmp = arr[0];
  }
}

function CreateArray(value) {
  var a = [value];
  a.foo = 42;
  return a;
}

var smi_arr = CreateArray(0);
var double_arr = CreateArray(0.5);
var obj_arr = CreateArray({});
var arrs = [smi_arr, double_arr, obj_arr];

var obj = {};
obj.boom = smi_arr;

f(arrs);
f(arrs);
%OptimizeFunctionOnNextCall(f);
f(arrs);

gc();
