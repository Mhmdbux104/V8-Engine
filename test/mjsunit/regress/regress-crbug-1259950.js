// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function test() {
  const obj = Object.create(null);
  class Base {
    constructor() {
      return obj;
    }
  }
  class C extends Base {
    #x = 1;
  }

  let c = new C();
  c = new C();
}
assertThrows(test, TypeError, "Cannot initialize #x twice on the same object");
