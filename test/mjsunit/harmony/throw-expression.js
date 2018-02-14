// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-throw-expression --allow-natives-syntax --no-always-opt --opt

function TestThrowExpr() {
  function throwExpr1() {
    true && throw new Error('test');
  }
  assertThrows(throwExpr1);

  function throwExpr2(args = throw new Error('test')) {}

  assertThrows(throwExpr2);
  assertDoesNotThrow(() => throwExpr2(1));

  function throwExpr3(v) {
    return v? true: throw new Error('test');
  }
  assertThrows(throwExpr3);
  assertDoesNotThrow(() => throwExpr2(1));

  function throwExpr4() {
    throw throw throw throw new Error('a');
  }
  assertThrows(throwExpr4);
}
TestThrowExpr();
