// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

(function() {
  var a = [20, 21, 22, 23];
  a.__proto__ = [10, 11, 12, 13];

  var values = [];
  var indices = [];
  function callback(value, index, object) {
    object.length = 2;
    values.push(value);
    indices.push(index);
  }
  a.forEach(callback);
  assertEquals([20, 21, 12, 13], values);
  assertEquals([0, 1, 2, 3], indices);
})();

// Test large sparse arrays where individual element iteration would take too
// long to complete in a reasonable amount of time, this verifies we skip
// uninteresting indexes in bulk
(function() {
  var b = [1, 2, 3];
  b[2555455] = 4;
  let sum = 0;
  b.forEach((value, index, object) => {sum += value});
  assertEquals(sum, 10)
  })();

// Test modifying a large sparse array during the forEach
(function() {
  var b = [1, 2];
  Object.defineProperty(b, 2, {
    get: function() {
      b[10] = 12;
      return 3;
    }
  });
  b[2555455] = 4;
  let sum = 0;
  b.forEach((value, index, object) => {sum += value});
  assertEquals(22, sum)
  })();

  (function() {
  var b = [1, 2];
  Object.defineProperty(b, 2, {
    get: function() {
      b[1] = 12;
      return 3;
    }
  });
  b[2555455] = 4;
  let sum = 0;
  b.forEach((value, index, object) => {sum += value});
  assertEquals(10, sum)
})();

// Make sure that sparse arrays with proxies are correctly recognized
(function() {
  var b = [1, 2, , 4];
  const handler = {
    get: function(target, prop, receiver) {
      if (prop === '2') {
        return 3;
      } else {
        return Reflect.get(...arguments);
      }
    },
    has: function(target, key) {
      if (key === '2') {
        return true;
      }
      return key in target;
    }
  };
  var c = new Proxy(b, handler);
  b[1000] = 5;
  %NormalizeElements(b);
  let sum = 0;
  c.forEach((value, index, object) => {sum += value});
  assertEquals(15, sum)
})();

// Test sparse dictionary elements on the prototype chain.
(function() {
  var b = [1, 2];
  Object.defineProperty(b, 2, {
    get: function() {
      b[1] = 12;
      return 3;
    }
  });
  b[1000] = 4;
  %NormalizeElements(b);
  let sum = 0;
  c = [];
  c.__proto__ = b;
  c.length = 1000 + 1;
  c.forEach((value, index, object) => {sum += value});
  assertEquals(10, sum)
})();
