// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*var __v_32228 = [
{
  body: function () {
      Promise.resolve = function () {
        return {};
      };
  }
}, {
  body: function () {
    var __v_32390 = {
      [Symbol.iterator]: function () {
        return {
        };
      }
    };
    var __v_32395 = [function () {},,,];
    var __v_32396 = Promise.race(__v_32395);
    var __v_32431 = {
      [Symbol.iterator]: function () {
      }
    };
  }
}];
function __f_6000(__v_32642) {
  try {
      __v_32642.body();
  } catch (__v_32643) {
  }
}
  __v_32228.forEach(__f_6000);*/

Promise.resolve = function() { return {}; };
Promise.race([function() {}]);
