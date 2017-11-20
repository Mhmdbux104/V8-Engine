// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// A regression test for a bug found during development of the "Cache WeakCell
// in JSFunction" feature.

let previous = null;

for (let i = 0; i < 1000000; ++i) {
  let o = {bar: function () {}, previous};
  previous = o;
}
