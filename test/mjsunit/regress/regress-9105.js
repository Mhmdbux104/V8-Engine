// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

let array = new Uint32Array(32);
array[10] = 10; array[20] = 20;

Array.prototype.sort.call(array);
assertEquals(32, array.length);
assertEquals(10, array[30]);
assertEquals(20, array[31]);

var ext_array = new Uint8Array(260);
for (let i = 0; i < ext_array.length; i++) {
  ext_array[i] = [i];
}
function ee_op_test_complex_func(sum) {
  for (var i = 0; i < 40; ++i) {
    sum += (ext_array[i] += 1);
    sum += (ext_array[i] -= 1);
  }
  return sum;
}
sum = 0;
sum = ee_op_test_complex_func(sum);
sum = ee_op_test_complex_func(sum);
%OptimizeFunctionOnNextCall(ee_op_test_complex_func);
sum = ee_op_test_complex_func(sum);
sum;
