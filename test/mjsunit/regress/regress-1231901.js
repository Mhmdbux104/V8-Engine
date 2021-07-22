// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax


function __f_9() {
}
function __f_10() {
}

try {
  __v_40 = function __f_14() {

    if (__v_41 !== 0 || 1 /
      __v_14 == 1 / __v_42) return;


    ;

  };
} catch (e) {}

__v_19 = new Function();

try {

  (function () {

    try {
      if (__v_13) {
        try {

          try {
          } catch (e) {}
          ;
        } catch (e) {}
      }
    } catch (e) {}
  })();

  try {
  } catch (e) {}
} catch (__v_120) {

  __v_17.__defineGetter__( function () {
  });


  if (__v_123 != null && typeof __v_123 == "object") try {
    Object.defineProperty(__v_123(), {
      get: function () {
        try {
          if (__v_121 != null && typeof __v_121 == "object") Object.defineProperty();
        } catch (e) {}
        try {
          {}
        } catch (e) {}
      }
    });
  } catch (e) {}


  1;

}
try {
  try {
    (function () {

      __v_131 = function () {
        try {
        } catch (e) {}
      }

    })();
  } catch (e) {}
} catch (__v_136) {
}
function __f_12(__v_139, __v_140) {
  try {
    if (__v_140) {

      new __f_10().__proto__ = __v_139;

    } else {

      __f_10.prototype = __v_139;

    }
  } catch (e) {}
}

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
              try {
                if (__v_13 != null && typeof __v_13 == "object") try {
                  Object.defineProperty(__v_13( 425463), {
                    set: function (value) {

                    }
                  });
                } catch (e) {}
              } catch (e) {}
            },
            set: function (value) {
              try {
              } catch (e) {}
            }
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
