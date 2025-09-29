// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --maglev-object-tracking

function __f_0(__v_1) {
  try {
    __v_5 = __v_1.call();
    do {
      const __v_8 = Array();
      __v_8[748] = Array;
    } while (__v_5 < null);
  } catch (e) {}
  return /* NumberMutator: Replaced 0 with -6 */-6;
}
__f_0(__f_0);
