// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --expose-gc


class Derived extends RegExp {
  constructor(a) {
    // Syntax Error
    const a = 1;
  }
}

let o = Reflect.construct(RegExp, [], Derived);
%DebugPrint(Derived);
%DebugPrint(o);
o.lastIndex = 0x1234;  // OOB write
gc();

try {
  new Derived();
} catch(e) {
  console.log(";;;;;;;;;;;;;;;;");
}
