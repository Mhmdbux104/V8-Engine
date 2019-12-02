// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

function call(cb) {
  cb.call(this, 42);
}

function bar() {
  function foo(arg) {
    %TurbofanStaticAssert(arg === 42);
  }
  %PrepareFunctionForOptimization(foo);

  call(foo);
}


%PrepareFunctionForOptimization(bar);
%PrepareFunctionForOptimization(call);
bar();
bar();
%OptimizeFunctionOnNextCall(bar);
bar();
