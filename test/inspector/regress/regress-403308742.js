// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

while (true) {
  function __f_5(__v_16, __v_17, __v_18) {
    WebAssembly.compile(new Uint8Array([7]), __f_5);
    function __f_6() { return JSON.stringify(this); }
    new Promise(__f_6);
    return __v_18;
  }
  function f() {
    Object.__proto__.__proto__ = new Proxy(f, {get : __f_5});
  }
  f();
}
