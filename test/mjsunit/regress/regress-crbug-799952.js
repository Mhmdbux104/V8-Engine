// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

var result_sentinel = {};
Object.defineProperty(Promise, Symbol.species, {
  value: function(f) {
    f(function() {}, function() {});
    return result_sentinel;
  }
});
assertSame(result_sentinel, WebAssembly.instantiate(new ArrayBuffer()));
