// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax

function issue() {
  let i = 0;
  function increment() {
    i = i + 1;
  }
  while (i < 100) {
    let prevI = i;
    increment();
    assertFalse(i == prevI);
    if (i == 20) %OptimizeOsr();
  }
}
%PrepareFunctionForOptimization(issue);
issue();


function issue2() {
  let i = 0;
  function read() {
    return i;
  }
  while (i < 100) {
    var prevI = read();
    i = i + 1;
    var curI = read();
    assertFalse(prevI == curI);
    if (i == 20) %OptimizeOsr();
  }
}
%PrepareFunctionForOptimization(issue2);
issue2();
