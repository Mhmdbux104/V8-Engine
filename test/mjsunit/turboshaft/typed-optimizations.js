// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --turboshaft --allow-natives-syntax

function add1(x) {
  let a = x ? 3 : 7;      // a = {3, 7}
  let r = -1;             // r = {-1}
  if (a < 5)              // then: a = {3}
    r = a + 2;            // r = {5}
  else                    // else: a = {7}
    r = a - 2;            // r = {5}
  const result = r + 1;   // result = {6}
  return result;
}

function loop1(x) {
  let result = 0;
  for(let i = 0; i < 10; ++i) {
    result += i;
  }
  return result;
}


let targets = [ /*add1, */loop1 ];
for(let f of targets) {
  %PrepareFunctionForOptimization(f);
  console.log(f(true));
  console.log(f(false));
  %OptimizeFunctionOnNextCall(f);
  console.log(f(true));
}


function test_store_low_double(array, sum) {
  array[0] = -1.25 + zero(); // + forces double type feedback
  return array[0];
}

function run_test(test_func, array, expected_result) {
  %PrepareFunctionForOptimization(test_func);
  for (var i = 0; i < 5; i++) test_func(array, 0);
  %OptimizeFunctionOnNextCall(test_func);
  var sum = 0;
  for (var i = 0; i < kRuns; i++) {
    console.log("i = ", i);
    sum = test_func(array, sum);
  }
  assertEquals(expected_result, sum);
  %DeoptimizeFunction(test_func);
  %ClearFunctionFeedback(test_func);
}

function zero() {
  return 0.0;
}
const kRuns = 1; // 10;


// Test loads and stores.
types = [Array, Int8Array, Uint8Array, Int16Array, Uint16Array, Int32Array,
         Uint32Array, Uint8ClampedArray, Float32Array, Float64Array];

const kElementCount = 40;
test_result_low_double = [-1.25, -1, 255, -1, 65535, -1, 0xFFFFFFFF, 0, -1.25, -1.25];

//for(var t = 0; t < types.length; ++t) {
  const t = 7;
//  var type = types[t];
  var type = Uint8ClampedArray;
  var a = new type(kElementCount);

  for(var i = 0; i < kElementCount; ++i) {
    a[i] = i;
  }
  console.log("t = ", t);
  run_test(test_store_low_double, a, 0);//test_result_low_double[t]);
//}
