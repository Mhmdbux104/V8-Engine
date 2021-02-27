// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let arr = [];
arr[1000] = 0x1234;

arr.__defineGetter__(256, function () {
  delete arr[256];
  arr.unshift(1.1);
  arr.length = 0;

  var __es_v0 = /\u2ca9/i.exec(1000 .toLocaleString());
});

Object.entries(arr).toString();
