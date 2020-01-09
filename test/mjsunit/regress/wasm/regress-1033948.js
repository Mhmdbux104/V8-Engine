// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var r = 0;
function u() {
  new Promise(async function() {
    const e = new Proxy({}, {
      get(e, n, t) {
        Object.defineProperty(r, "2", {
          get: new Promise(function(n) {
            console.trace();
          }).then
        });
      }
    });
    new WebAssembly.Global(e, 0x400000000000000);
  })
}
u();
