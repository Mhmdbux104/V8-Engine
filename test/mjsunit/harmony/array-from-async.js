// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-array-from-async

async function* asyncGen(n) {
  for (let i = 0; i < n; i++) yield i * 2;
}

(async function TestArrayFromAsync() {
  print("Inside Test---------------------")
  const arr = await Array.fromAsync(asyncGen(4));
  print(arr);
  assertEquals([0, 2, 4, 7], arr); // should fail
})();

// (async function TestArrayFromAsyncWithMapping() {
//   const arr = await Array.fromAsync(asyncGen(4), v => v **2);
//   print(arr);
//   assertEquals([0, 4, 16, 36], arr);
// })();
