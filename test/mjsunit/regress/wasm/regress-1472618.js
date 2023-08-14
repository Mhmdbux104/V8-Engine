// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

WebAssembly.index = WebAssembly;
WebAssembly.toString = function() {
  this.instantiate();
  throw new Error("foo");
};
WebAssembly.initial = WebAssembly;
new WebAssembly.Memory(WebAssembly);
