// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --maglev

var count = 0;

function foo(x, y) {
  if (x !== y) {
    count += 1;
  }
}

var a = [4.2,,];

function bar() {
  foo(a[1]);
}

for (var i = 0; i < 1e5; ++i) {
  foo(a[1]);
}

assertEquals(0, count);
