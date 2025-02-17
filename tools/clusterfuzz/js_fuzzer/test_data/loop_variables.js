// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let __v_0 = 0;

function __f_0(__v_1, __v_2) {
  for (const __v_3 = __v_1; __v_3 < 10000; __v_3++) {
    console.log(__v_2);
  }
}

let __v_4 = false;

{
  let __v_5 = 10;
  while(something) {
    __v_0++;
    if (__v_0 > 5) break;
  }

  let __v_6 = "";
  do {
    __v_6 + "...";
  } while (call() || __v_4 > 0);
  console.log(__v_6);
}

let __v_7 = 0;
let __v_8 = 0;
let __v_9 = 0;
let __v_10 = 0;

while (call(__v_7)) {
  console.log(__v_8);
  __v_7 = __v_8;
  try {
    for (; __v_9 < 2; __v_9++) {
      {
        console.log(__v_10);
      }
    } 
  } catch(e) {}
  __v_10++;
}
