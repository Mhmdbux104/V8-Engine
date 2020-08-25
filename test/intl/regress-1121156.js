// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-intl-segmenter --expose-gc

__callGC = function () {
    gc();
};
{
  let __v_18 = new Intl.Segmenter();
  let __v_20 = __v_18.segment();
  let __v_21 = 0;
    for (let {
    } of __v_20) {
        __v_20 =  __callGC();
    }
}
{
}
