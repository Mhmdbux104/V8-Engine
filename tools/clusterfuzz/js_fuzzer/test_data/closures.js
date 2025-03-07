// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let a = 0;
let b = 0;

// Basic cases where closures can be transformed.

(() => {
  const b = 1;
  foo(a + b);
})();

(() => {
  const a = 1;
  for (let c = 0; c < a; c++) foo(a + b + c + d);
})();

(function bar() {
  const b = 1;
  for (let c = 0; c < a; c++) foo(a + b + c + d);
})();

(function bar() {
  const a = 1;
  for (let c = 0; c < a; c++) foo(a + b + c + d);
})();

(function () {
  const b = 1;
  for (let c = 0; c < a; c++) foo(a + b + c + d);
})();

(function () {
  const a = 1;
  for (let c = 0; c < a; c++) foo(a + b + c + d);
})();

// Can't be transformed due to a self reference.
(function bar(val) {
  if (val <= 0) return;
  const a = 1;
  bar(val - a);
})(5);

// Normal function definition.
function foo2() {
  let a = 0;
  for (let c = 0; c < a; c++) foo(a + b + c + d);
}

// Function expression (but no call).
const f = function foo3() {
  const b = 0;
  for (let c = 0; c < a; c++) foo(a + b + c + d);
};

// Not top-level scope.
{
  (() => {
    const a = 1;
    for (let c = 0; c < a; c++) foo(a + b + c + d);
  })();
}

// Not top-level scope.
function foo3() {
  (() => {
    const a = 1;
    for (let c = 0; c < a; c++) foo(a + b + c + d);
  })();
}

// Various name collision examples.
(function () {
  const col1 = 1;
})();

const col1 = 2;

(function () {
  var col2 = 1;
})();

col2 = 2;

var col3 = 2;

(function () {
  var col3 = 1;
})();

var col4 = 2;

(function () {
  col4 = 1;
})();
