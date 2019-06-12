// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function setupArrayReduce(length) {
  var a = new Array(length);
  for (var i=0;i<length;i++) {
    a[i] = ''+i;
  }
  return Object.freeze(a);
}

const frozenArrayReduce = setupArrayReduce(200);

const reducer = (accumulator, currentValue) => accumulator + Number(currentValue);

function driverArrayReduce(n) {
  let result = 0;
  for (var i=0;i<n;i++) {
    result = frozenArrayReduce.reduce(reducer);
  }
  return result;
}

function ArrayReduce() {
  driverArrayReduce(1e3);
}

function ArrayReduceWarmUp() {
  driverArrayReduce(1e1);
  driverArrayReduce(1e2);
}

createSuite('ArrayReduce', 10, ArrayReduce, ArrayReduceWarmUp);

function driverArrayReduceRight(n) {
  let result = 0;
  for (var i=0;i<n;i++) {
    result = frozenArrayReduce.reduceRight(reducer);
  }
  return result;
}

function ArrayReduceRight() {
  driverArrayReduceRight(1e3);
}

function ArrayReduceRightWarmUp() {
  driverArrayReduceRight(1e1);
  driverArrayReduceRight(1e2);
}

createSuite('ArrayReduceRight', 10, ArrayReduceRight, ArrayReduceRightWarmUp);
