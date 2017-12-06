// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function benchy(name, test, testSetup) {
  new BenchmarkSuite(name, [1000],
      [
        new Benchmark(name, false, false, 0, test, testSetup, ()=>{})
      ]);
}

benchy('NaiveFindIndexReplacement', NaiveFindIndex, NaiveFindIndexSetup);
benchy('DoubleFindIndex', DoubleFindIndex, DoubleFindIndexSetup);
benchy('SmiFindIndex', SmiFindIndex, SmiFindIndexSetup);
benchy('FastFindIndex', FastFindIndex, FastFindIndexSetup);
benchy('GenericFindIndex', GenericFindIndex, ObjectFindIndexSetup);
benchy('OptFastFindIndex', OptFastFindIndex, FastFindIndexSetup);

let find_index_array;
// Initialize func variable to ensure the first test doesn't benefit from
// global object property tracking.
let find_index_func = 0;
let find_index_result;
const find_index_array_size = 100;
const find_index_max_index = find_index_array_size - 1;

// Although these functions have the same code, they are separated for
// clean IC feedback.
function DoubleFindIndex() {
  find_index_result = find_index_array.findIndex(find_index_func);
}
function SmiFindIndex() {
  find_index_result = find_index_array.findIndex(find_index_func);
}
function FastFindIndex() {
  find_index_result = find_index_array.findIndex(find_index_func);
}

// Make sure we inline the callback, pick up all possible TurboFan
// optimizations.
function RunOptFastFindIndex(multiple) {
  // Use of variable multiple in the callback function forces
  // context creation without escape analysis.
  //
  // Also, the arrow function requires inlining based on
  // SharedFunctionInfo.
  find_index_result =
      find_index_array.findIndex((v, i, a) => v === `value ${multiple}`);
}

// Don't optimize because I want to optimize RunOptFastFindIndex with a parameter
// to be used in the callback.
%NeverOptimizeFunction(OptFastFindIndex);
function OptFastFindIndex() { RunOptFastFindIndex(find_index_max_index); }

function NaiveFindIndex() {
  let index = -1;
  const length = find_index_array == null ? 0 : find_index_array.length;

  for (let index = 0; index < length; index++) {
    const value = find_index_array[index];
    if (find_index_func(value, index, find_index_array)) {
      find_index_result = value;
      break;
    }
  }
}

function GenericFindIndex() {
  find_index_result = Array.prototype.findIndex.call(find_index_array,
                                                     find_index_func);
}

function NaiveFindIndexSetup() {
  // Prime NaiveFindIndex with polymorphic cases.
  find_index_array = [1, 2, 3];
  find_index_func = (v, i, a) => v === find_index_max_index;
  NaiveFindIndex();
  NaiveFindIndex();
  find_index_array = [3.4]; NaiveFindIndex();
  find_index_array = new Array(10); find_index_array[0] = 'hello';
  NaiveFindIndex();
  SmiFindIndexSetup();
  delete find_index_array[1];
}

function SmiFindIndexSetup() {
  find_index_array = Array.from({ length: find_index_array_size }, (_, i) => i);
  find_index_func = (value, index, object) => value === find_index_max_index;
}

function DoubleFindIndexSetup() {
  find_index_array = Array.from({ length: find_index_array_size },
                                (_, i) => i + 0.5);
  find_index_func =
      (value, index, object) => value === find_index_max_index + 0.5;
}

function FastFindIndexSetup() {
  find_index_array = Array.from({ length: find_index_array_size },
                                (_, i) => `value ${i}`);
  find_index_func =
      (value, index, object) => value === `value ${find_index_max_index}`;
}

function ObjectFindIndexSetup() {
  find_index_array = { length: find_index_array_size };
  for (let i = 0; i < find_index_array_size; i++) {
    find_index_array[i] = i;
  }
  find_index_func = (value, index, object) => value === find_index_max_index;
}
