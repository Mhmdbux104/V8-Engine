// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-array-grouping

assertEquals(Array.prototype[Symbol.unscopables].groupBy, true);

var array = [-0, 1, 0, 2];
var groupBy = () => {
  let result = array.groupBy(v => v > 0);
  result = Array.from(Object.entries(result));
  return result;
}

// entry order matters
assertEquals(groupBy(), [
  ['false', [-0, 0]],
  ['true', [1, 2]],
]);

Object.defineProperty(array, 4, {
  enumerable: true,
  configurable: true,
  writable: true,
  value: 3,
});
assertEquals(groupBy(), [
  ['false', [-0, 0]],
  ['true', [1, 2, 3]],
]);

Object.defineProperty(array, 5, {
  enumerable: true,
  configurable: true,
  get: () => 4,
});
var result = groupBy();
assertEquals(result, [
  ['false', [-0, 0]],
  ['true', [1, 2, 3, 4]],
]);
assertSame(result[0][1][0], -0);


// check array changed by callbackfn
var array = [-0, 0, 1, 2];
groupBy = () => {
  let result = array.groupBy((v, idx) => {
    if (idx === 1) {
      array[2] = {a: 'b'};
    }
    return v > 0;
  });
  result = Array.from(Object.entries(result));
  return result;
}

assertEquals(groupBy(), [
  ['false', [-0, 0, {a: 'b'}]],
  ['true', [2]],
]);


// check proto elements
var array = [,];
var groupBy = () => {
  let result = array.groupBy(v => v);
  result = Array.from(Object.entries(result));
  return result;
}

assertEquals(groupBy(), [
  ['undefined', [,]],
]);

array.__proto__.push(6);
assertEquals(groupBy(), [
  ['6', [6]],
]);

// plain objects
var array = {
  '0': -1,
  '1': 1,
  '3': 2,
  length: 4,
};
var groupBy = () => {
  let result = Array.prototype.groupBy.call(array, v => v > 0);
  result = Array.from(Object.entries(result));
  return result;
};
assertEquals(groupBy(), [
  ['false', [-1, undefined]],
  ['true', [1, 2]],
]);
var array = {
  '0': -1,
  '1': 1,
  '3': 2,
  length: 3,
};
assertEquals(groupBy(), [
  ['false', [-1, undefined]],
  ['true', [1]],
]);

// callbackfn throws
var array = [-0, 1, 0, 2];
assertThrows(
  () => array.groupBy(() => { throw new Error('foobar'); }),
  Error,
  'foobar'
);


// ToPropertyKey throws
var array = [-0, 1, 0, 2];
assertThrows(
  () => array.groupBy(() => {
    return {
      toString() {
        throw new Error('foobar');
      },
    };
  }),
  Error,
  'foobar'
);


// callbackfn is not callable
var array = [-0, 1, 0, 2];
assertThrows(
  () => array.groupBy('foobar'),
  TypeError,
);
