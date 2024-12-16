// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --invocation-count-for-osr=1

// Create a Int32 heap slot in script context.
let a;
function write(i) {
  a = i;
}
%PrepareFunctionForOptimization(write);
write(0x4fff0000);
%OptimizeFunctionOnNextCall(write);
write(0x4fff0000);

function foo(o) {
  // Forces the load to be through the runtime C++ code.
  with (o) {
    return a != null;
  }
}
foo({});
