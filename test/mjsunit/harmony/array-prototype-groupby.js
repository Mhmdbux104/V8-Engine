// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-array-grouping

const variants = ['groupBy', 'groupByToMap'];
for (const variant of variants) {
  var array = [-0, 0, 1, 2];

  function groupBy() {
    let result = array[variant](v => v > 0);
    if (variant === 'groupByToMap') {
      result = Object.fromEntries(result.entries());
    }
    return result;
  }

  assertEquals(groupBy(), {
    'true': [1, 2],
    'false': [-0, 0],
  });

  Object.defineProperty(array, 4, {
    enumerable: true,
    configurable: true,
    writable: true,
    value: 3,
  });
  assertEquals(groupBy(), {
    'true': [1, 2, 3],
    'false': [-0, 0],
  });

  Object.defineProperty(array, 5, {
    enumerable: true,
    configurable: true,
    get: () => 4,
  });
  var result = groupBy();
  assertEquals(result, {
    'true': [1, 2, 3, 4],
    'false': [-0, 0],
  });
  assertSame(result['false'][0], -0);
}

// check section groupByToMap 6.d
var array = [-0, 0];
var result = array.groupByToMap(v => v);
assertEquals(result.get(0), [-0, 0]);


// check array changed by callbackfn
for (const variant of variants) {
  var array = [-0, 0, 1, 2];

  function groupBy() {
    let result = array[variant]((v, idx) => {
      if (idx === 1) {
        array[2] = {a: 'b'};
      }
      return v > 0;
    });
    if (variant === 'groupByToMap') {
      result = Object.fromEntries(result.entries());
    }
    return result;
  }

  assertEquals(groupBy(), {
    'true': [2],
    'false': [-0, 0, {a: 'b'}],
  });
}

// check proto elements
var array = [,];
for (const variant of variants) {
  function groupBy() {
    let result = array[variant](v => v);
    if (variant === 'groupByToMap') {
      result = Object.fromEntries(result.entries());
    }
    return result;
  }

  assertEquals(groupBy(), {
    'undefined': [,],
  });
}
array.__proto__.push(6);
for (const variant of variants) {
  function groupBy() {
    let result = array[variant](v => v);
    if (variant === 'groupByToMap') {
      result = Object.fromEntries(result.entries());
    }
    return result;
  }

  assertEquals(groupBy(), {
    '6': [6],
  });
}
