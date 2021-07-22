// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax

function __f_12(a, b) {
  if (b) {
    new __f_10().__proto__ = a;
  } else {
    __f_10.prototype = a;
  }
}

function __f_9() {}
function __f_10() {}

function __f_13(__v_141, __v_142, __v_143) {
  try {
    var __v_145 = __v_141 ? new __f_9() : {};
  } catch (e) {}
  try {
    __v_102(nop());
  } catch (e) {}
  try {
    if (__v_142) {
      try {
        __f_13(__v_145);
      } catch (e) {}
      try {
        __callRandomFunction(__v_143, 210075, __getRandomObject(543838));
      } catch (e) {}
      try {
        __v_104(nop());
      } catch (e) {}
      try {
        __f_12(__v_145, __v_143);
      } catch (e) {}
      try {
        __v_18(nop());
      } catch (e) {}
    } else {
      try {
        __f_12(__v_145, __v_143);
      } catch (e) {}
      try {
        if (__v_17 != null && typeof __v_17 == "object") try {
          Object.defineProperty(__v_17, __getRandomProperty(__v_17, 1023201), {
            get: function () {
              if (__v_13 != null && typeof __v_13 == "object") {
                Object.defineProperty(__v_13( 425463), {
                  set: function (value) {}
                });
              }
            },
            set: function (value) {}
          });
        } catch (e) {}
        __v_102(nop());
      } catch (e) {}
      try {
      } catch (e) {}
    }
  } catch (e) {}
}

(function () {
  for (var __v_146 = 0; __v_146 < 4; __v_146++) {
    var __v_147 = (__v_146 & 1) != 0;
    var __v_148 = (__v_146 & 2) != 0;
    __f_13(__v_148, true, __v_147);
    var __v_149 = __f_13(__v_148, false, __v_147);
    __f_13(__v_148, false, __v_147, __v_149);
  }
})();
