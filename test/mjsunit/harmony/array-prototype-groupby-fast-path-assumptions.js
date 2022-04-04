// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-array-grouping

// Test OOB indexing on fast path.
let arr1 = [];
for (let i = 0; i < 32; i++) arr1.push(i);
arr1.groupBy(() => {
  // Pop more than half the elements to trigger right-triming of the elements
  // FixedArray.
  for (let i = 0; i < arr1.length / 2 + 1; i++) {
    arr1.pop();
  }
});

// Test result ElementsKind deduction on fast path.
//
// Initial Smi array, but due to length truncation result is not a Smi array.
let arr2 = [0,1,2,3,4,5,6,7,8,9];
arr2.groupBy(() => { arr2.length = 2; });
