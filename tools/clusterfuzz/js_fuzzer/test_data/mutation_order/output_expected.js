// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

//Script mutator: using extra mutations
//Script mutator: using shuffled mutators

// Original: mutation_order/input.js
try {
  var __v_0 =
  /* NumberMutator: Replaced 1 with 16 */
  16;
} catch (e) {}

try {
  var __v_1 = 'str';
} catch (e) {}

try {
  var __v_2 = undefined;
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  /* VariableMutator: Replaced __v_0 with __v_1 */

  /* VariableMutator: Replaced __v_0 with __v_0 */

  /* VariableMutator: Replaced __v_0 with __v_0 */
  __v_1[__getRandomProperty(
  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_2,
  /* NumberMutator: Replaced 563500 with 563510 */
  563510)] = __getRandomObject(
  /* NumberMutator: Replaced 915735 with 915810 */
  915810), __callGC();
} catch (e) {}

try {
  var __v_3 = {
    /* NumberMutator: Replaced 0 with 15 */
    15:
    /* NumberMutator: Replaced 1 with 3886033804381185 */
    3886033804381185
  };
} catch (e) {}

function __f_0(__v_4, __v_5) {
  return (
    /* VariableMutator: Replaced __v_0 with __v_3 */

    /* VariableMutator: Replaced __v_4 with __v_0 */
    __v_3 +
    /* VariableMutator: Replaced __v_1 with __v_2 */

    /* VariableMutator: Replaced __v_5 with __v_1 */
    __v_2
  );
}

/* VariableOrObjectMutator: Random mutation */
try {
  if (
  /* VariableMutator: Replaced __v_0 with __v_0 */

  /* VariableMutator: Replaced __v_3 with __v_0 */

  /* VariableMutator: Replaced __v_1 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_1 */
  __v_0 != null && typeof
  /* VariableMutator: Replaced __v_2 with __v_1 */

  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_1 == "object") {
    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_1 with __v_3 */

      /* VariableMutator: Replaced __v_0 with __v_1 */
      __v_3, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_0 */
      __v_0,
      /* NumberMutator: Replaced 809602 with 809609 */
      809609), {
        get: function () {
          try {
            /* VariableMutator: Replaced __v_0 with __v_0 */

            /* VariableMutator: Replaced __v_3 with __v_0 */

            /* VariableMutator: Replaced __v_1 with __v_3 */
            __v_0[__getRandomProperty(
            /* VariableMutator: Replaced __v_0 with __v_3 */
            __v_3,
            /* NumberMutator: Replaced 226891 with 226881 */
            226881)] = {
              valueOf: function () {
                return (
                  /* NumberMutator: Replaced 0 with -1073741825 */
                  -1073741825
                );
              }
            }, __callGC();
          } catch (e) {}

          return __getRandomObject(
          /* NumberMutator: Replaced 862244 with 862242 */
          862242);
        },
        set: function (value) {
          try {
            __callRandomFunction(
            /* VariableMutator: Replaced __v_0 with __v_3 */

            /* VariableMutator: Replaced __v_2 with __v_0 */
            __v_3,
            /* NumberMutator: Replaced 221737 with 221745 */
            221745, new Number(
            /* NumberMutator: Replaced 0 with 1 */
            1),
            /* VariableMutator: Replaced __v_0 with __v_1 */

            /* VariableMutator: Replaced __v_3 with __v_0 */
            __v_1, __getRandomObject(
            /* NumberMutator: Replaced 264842 with 264832 */
            264832),
            /* VariableMutator: Replaced __v_0 with __v_3 */

            /* VariableMutator: Replaced __v_0 with __v_0 */
            __v_3, __getRandomObject(
            /* NumberMutator: Replaced 766748 with 766760 */
            766760),
            /* NumberMutator: Replaced 2147483649 with 2147483638 */
            2147483638);
          } catch (e) {}

          try {
            /* VariableMutator: Replaced __v_2 with __v_0 */

            /* VariableMutator: Replaced __v_2 with __v_2 */

            /* VariableMutator: Replaced __v_1 with __v_2 */
            __v_0[__getRandomProperty(
            /* VariableMutator: Replaced __v_2 with __v_1 */
            __v_1,
            /* NumberMutator: Replaced 761771 with 761755 */
            761755)], __callGC();
          } catch (e) {}
        }
      });
    } catch (e) {}

    /* ExpressionMutator: Cloned sibling */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_1 with __v_2 */
      __v_2, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_2 */
      __v_2,
      /* NumberMutator: Replaced 809602 with 809592 */
      809592), {
        get: function () {
          try {
            /* VariableMutator: Replaced __v_0 with __v_1 */
            __v_1[__getRandomProperty(
            /* VariableMutator: Replaced __v_0 with __v_1 */
            __v_1,
            /* NumberMutator: Replaced 226891 with 226876 */
            226876)] = {
              valueOf: function () {
                return (
                  /* NumberMutator: Replaced 0 with 2 */
                  2
                );
              }
            }, __callGC();
          } catch (e) {}

          return __getRandomObject(
          /* NumberMutator: Replaced 862244 with 860457 */
          860457);
        },
        set: function (value) {
          try {
            __callRandomFunction(
            /* VariableMutator: Replaced __v_0 with __v_3 */
            __v_3,
            /* NumberMutator: Replaced 221737 with 221739 */
            221739, new Number(
            /* NumberMutator: Replaced 0 with -11 */
            -11),
            /* VariableMutator: Replaced __v_0 with __v_0 */
            __v_0, __getRandomObject(
            /* NumberMutator: Replaced 264842 with 264832 */
            264832),
            /* VariableMutator: Replaced __v_0 with __v_1 */
            __v_1, __getRandomObject(
            /* NumberMutator: Replaced 766748 with 766741 */
            766741),
            /* NumberMutator: Replaced 2147483649 with 2147483634 */
            2147483634);
          } catch (e) {}

          try {
            /* VariableMutator: Replaced __v_2 with __v_2 */
            __v_2[__getRandomProperty(
            /* VariableMutator: Replaced __v_2 with __v_2 */
            __v_2,
            /* NumberMutator: Replaced 761771 with 761780 */
            761780)], __callGC();
          } catch (e) {}
        }
      });
    } catch (e) {}

    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_1 with __v_0 */
      __v_0, __getRandomProperty(__v_0,
      /* NumberMutator: Replaced 809602 with 4294967296 */
      4294967296), {
        get: function () {
          /* ExpressionMutator: Repeated */
          try {
            /* VariableMutator: Replaced __v_0 with __v_0 */
            __v_0[__getRandomProperty(
            /* VariableMutator: Replaced __v_0 with __v_2 */
            __v_2,
            /* NumberMutator: Replaced 226891 with 226906 */
            226906)] = {
              valueOf: function () {
                return (
                  /* NumberMutator: Replaced 0 with -3 */
                  -3
                );
              }
            }, __callGC();
          } catch (e) {}

          /* ExpressionMutator: Repeated */
          try {
            /* VariableMutator: Replaced __v_3 with __v_3 */

            /* VariableMutator: Replaced __v_0 with __v_3 */
            __v_3[__getRandomProperty(__v_3,
            /* NumberMutator: Replaced 226891 with 226877 */
            226877)] = {
              valueOf: function () {
                return (
                  /* NumberMutator: Replaced 0 with 463 */
                  463
                );
              }
            }, __callGC();
          } catch (e) {}

          try {
            __v_3[__getRandomProperty(__v_3, 226877)] = {
              valueOf: function () {
                return 463;
              }
            }, __callGC();
          } catch (e) {}

          return __getRandomObject(
          /* NumberMutator: Replaced 862244 with 862248 */
          862248);
        },
        set: function (value) {
          /* ExpressionMutator: Repeated */
          try {
            __callRandomFunction(
            /* VariableMutator: Replaced __v_0 with __v_0 */
            __v_0,
            /* NumberMutator: Replaced 221737 with 221725 */
            221725, new Number(
            /* NumberMutator: Replaced 0 with 3 */
            3),
            /* VariableMutator: Replaced __v_0 with __v_1 */
            __v_1, __getRandomObject(
            /* NumberMutator: Replaced 264842 with 1 */
            1),
            /* VariableMutator: Replaced __v_0 with __v_2 */
            __v_2, __getRandomObject(
            /* NumberMutator: Replaced 766748 with 766743 */
            766743),
            /* NumberMutator: Replaced 2147483649 with 2147483648 */
            2147483648);
          } catch (e) {}

          try {
            __callRandomFunction(__v_0, 221725, new Number(3), __v_1, __getRandomObject(1), __v_2, __getRandomObject(766743), 2147483648);
          } catch (e) {}

          /* ExpressionMutator: Cloned sibling */
          try {
            /* VariableMutator: Replaced __v_0 with __v_1 */

            /* VariableMutator: Replaced __v_2 with __v_0 */
            __v_1[__getRandomProperty(__v_1,
            /* NumberMutator: Replaced 761771 with 761770 */
            761770)], __callGC();
          } catch (e) {}

          /* ExpressionMutator: Repeated */
          try {
            /* VariableMutator: Replaced __v_2 with __v_2 */
            __v_2[__getRandomProperty(
            /* VariableMutator: Replaced __v_2 with __v_1 */
            __v_1,
            /* NumberMutator: Replaced 761771 with 761758 */
            761758)], __callGC();
          } catch (e) {}

          try {
            __v_1[__getRandomProperty(__v_1, 761770)], __callGC();
          } catch (e) {}
        }
      });
    } catch (e) {}

    /* ExpressionMutator: Cloned sibling */
    try {
      Object.defineProperty(__v_3, __getRandomProperty(__v_0, 809609), {
        get: function () {
          try {
            __v_0[__getRandomProperty(__v_3, 226881)] = {
              valueOf: function () {
                return -1073741825;
              }
            }, __callGC();
          } catch (e) {}

          return __getRandomObject(862242);
        },
        set: function (value) {
          try {
            __callRandomFunction(__v_3, 221745, new Number(1), __v_1, __getRandomObject(264832), __v_3, __getRandomObject(766760), 2147483638);
          } catch (e) {}

          try {
            __v_0[__getRandomProperty(__v_1, 761755)], __callGC();
          } catch (e) {}
        }
      });
    } catch (e) {}
  }
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_0 */
  __f_0(
  /* VariableMutator: Replaced __v_1 with __v_2 */

  /* VariableMutator: Replaced __v_0 with __v_1 */
  __v_2,
  /* NumberMutator: Replaced 3 with 14 */
  14);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_0(
  /* VariableMutator: Replaced __v_1 with __v_1 */
  __v_1,
  /* NumberMutator: Replaced 3 with 8 */
  8);
} catch (e) {}

try {
  __f_0(__v_1, 8);
} catch (e) {}

function __f_1(__v_6) {
  return (
    /* FunctionCallMutator: Replaced __f_0 with __f_1 */
    __f_1(
    /* VariableMutator: Replaced __v_2 with __v_2 */

    /* VariableMutator: Replaced __v_6 with __v_2 */
    __v_2,
    /* VariableMutator: Replaced __v_3 with __v_1 */

    /* VariableMutator: Replaced __v_6 with __v_3 */
    __v_1)
  );
}

/* ExpressionMutator: Repeated */

/* VariableOrObjectMutator: Random mutation */
try {
  /* VariableMutator: Replaced __v_0 with __v_2 */

  /* VariableMutator: Replaced __v_2 with __v_0 */

  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_2[__getRandomProperty(
  /* VariableMutator: Replaced __v_0 with __v_1 */
  __v_1,
  /* NumberMutator: Replaced 159239 with 159234 */
  159234)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_2 with __v_2 */

  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_2[__getRandomProperty(__v_2,
  /* NumberMutator: Replaced 159239 with 159243 */
  159243)], __callGC();
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  /* VariableMutator: Replaced __v_2 with __v_1 */

  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_1[__getRandomProperty(__v_1,
  /* NumberMutator: Replaced 563500 with 563502 */
  563502)] = __getRandomObject(
  /* NumberMutator: Replaced 915735 with 915746 */
  915746), __callGC();
} catch (e) {}

try {
  __v_2[__getRandomProperty(__v_2, 159243)], __callGC();
} catch (e) {}

try {
  __v_1[__getRandomProperty(__v_1, 563502)] = __getRandomObject(915746), __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __callRandomFunction(
  /* VariableMutator: Replaced __v_2 with __v_0 */

  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_0,
  /* NumberMutator: Replaced 1030779 with 9007199254740991 */
  9007199254740991, __getRandomObject(
  /* NumberMutator: Replaced 917628 with 917638 */
  917638),
  /* NumberMutator: Replaced NaN with NaN */
  NaN, new Boolean(true),
  /* VariableMutator: Replaced __v_1 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_1 */
  __v_3, __getRandomObject(
  /* NumberMutator: Replaced 360279 with -9007199254740990 */
  -9007199254740990),
  /* NumberMutator: Replaced 1073741823 with 1073741832 */
  1073741832, __getRandomObject(
  /* NumberMutator: Replaced 678601 with 678596 */
  678596));
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __callRandomFunction(
  /* VariableMutator: Replaced __v_2 with __v_2 */
  __v_2,
  /* NumberMutator: Replaced 1030779 with 1030772 */
  1030772, __getRandomObject(
  /* NumberMutator: Replaced 917628 with 917635 */
  917635),
  /* NumberMutator: Replaced NaN with NaN */
  NaN, new Boolean(true),
  /* VariableMutator: Replaced __v_1 with __v_1 */
  __v_1, __getRandomObject(
  /* NumberMutator: Replaced 360279 with 360278 */
  360278),
  /* NumberMutator: Replaced 1073741823 with 1073741836 */
  1073741836, __getRandomObject(
  /* NumberMutator: Replaced 678601 with 678592 */
  678592));
} catch (e) {}

try {
  __callRandomFunction(__v_2, 1030772, __getRandomObject(917635), NaN, new Boolean(true), __v_1, __getRandomObject(360278), 1073741836, __getRandomObject(678592));
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_2 with __v_0 */

  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_3[__getRandomProperty(
  /* VariableMutator: Replaced __v_0 with __v_3 */
  __v_3,
  /* NumberMutator: Replaced 446763 with 446758 */
  446758)] =
  /* NumberMutator: Replaced 0 with -2147483649 */
  -2147483649, __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_2 with __v_2 */

  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_2[__getRandomProperty(__v_2,
  /* NumberMutator: Replaced 446763 with 446757 */
  446757)] =
  /* NumberMutator: Replaced 0 with 12 */
  12, __callGC();
} catch (e) {}

try {
  __v_2[__getRandomProperty(__v_2, 446757)] = 12, __callGC();
} catch (e) {}

try {
  if (
  /* VariableMutator: Replaced __v_3 with __v_2 */

  /* VariableMutator: Replaced __v_3 with __v_3 */

  /* VariableMutator: Replaced __v_2 with __v_3 */

  /* VariableMutator: Replaced __v_1 with __v_2 */
  __v_2 != null && typeof
  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_1 with __v_0 */
  __v_3 == "object") {
    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_3 with __v_3 */

      /* VariableMutator: Replaced __v_1 with __v_3 */
      __v_3, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_0 */
      __v_0,
      /* NumberMutator: Replaced 21590 with 22667 */
      22667), {
        value: __getRandomObject(
        /* NumberMutator: Replaced 117275 with 117286 */
        117286)
      });
    } catch (e) {}

    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_3 with __v_1 */
      __v_1, __getRandomProperty(__v_2,
      /* NumberMutator: Replaced 21590 with 21602 */
      21602), {
        value: __getRandomObject(
        /* NumberMutator: Replaced 117275 with 117288 */
        117288)
      });
    } catch (e) {}

    try {
      Object.defineProperty(__v_1, __getRandomProperty(__v_2, 21602), {
        value: __getRandomObject(117288)
      });
    } catch (e) {}

    /* ExpressionMutator: Cloned sibling */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_3 with __v_3 */
      __v_3, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_1 */
      __v_1,
      /* NumberMutator: Replaced 21590 with 21577 */
      21577), {
        value: __getRandomObject(
        /* NumberMutator: Replaced 117275 with 117077 */
        117077)
      });
    } catch (e) {}
  }
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  %DeoptimizeFunction(__f_1);
} catch (e) {}

try {
  if (
  /* VariableMutator: Replaced __v_1 with __v_3 */

  /* VariableMutator: Replaced __v_2 with __v_1 */

  /* VariableMutator: Replaced __v_2 with __v_2 */

  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_3 != null && typeof
  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_0 */
  __v_3 == "object") {
    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_2 with __v_3 */

      /* VariableMutator: Replaced __v_0 with __v_2 */
      __v_3, __getRandomProperty(
      /* VariableMutator: Replaced __v_2 with __v_3 */
      __v_3,
      /* NumberMutator: Replaced 952377 with 952376 */
      952376), {
        get: function () {
          return (
            /* NumberMutator: Replaced 1073741823 with 6786515675693057 */
            6786515675693057
          );
        },
        set: function (value) {}
      });
    } catch (e) {}

    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_2 with __v_1 */
      __v_1, __getRandomProperty(
      /* VariableMutator: Replaced __v_2 with __v_2 */
      __v_2,
      /* NumberMutator: Replaced 952377 with 952369 */
      952369), {
        get: function () {
          return (
            /* NumberMutator: Replaced 1073741823 with 1073741820 */
            1073741820
          );
        },
        set: function (value) {}
      });
    } catch (e) {}

    /* ExpressionMutator: Cloned sibling */
    try {
      Object.defineProperty(__v_3, __getRandomProperty(__v_3, 952376), {
        get: function () {
          return 6786515675693057;
        },
        set: function (value) {}
      });
    } catch (e) {}

    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_2 with __v_2 */
      __v_2, __getRandomProperty(__v_3,
      /* NumberMutator: Replaced 952377 with 952381 */
      952381), {
        get: function () {
          return (
            /* NumberMutator: Replaced 1073741823 with -4294967297 */
            -4294967297
          );
        },
        set: function (value) {}
      });
    } catch (e) {}
  }
} catch (e) {}

try {
  if (
  /* VariableMutator: Replaced __v_2 with __v_0 */

  /* VariableMutator: Replaced __v_3 with __v_2 */

  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_3 with __v_0 */
  __v_0 != null && typeof
  /* VariableMutator: Replaced __v_3 with __v_2 */

  /* VariableMutator: Replaced __v_3 with __v_3 */
  __v_2 == "object") {
    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_2 with __v_3 */

      /* VariableMutator: Replaced __v_3 with __v_2 */
      __v_3, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_1 */
      __v_1,
      /* NumberMutator: Replaced 260219 with 260219 */
      260219), {
        get: function () {
          return new Boolean(true);
        },
        set: function (value) {}
      });
    } catch (e) {}

    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_2 with __v_2 */
      __v_2, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_2 */
      __v_2,
      /* NumberMutator: Replaced 260219 with 260228 */
      260228), {
        get: function () {
          return new Boolean(true);
        },
        set: function (value) {}
      });
    } catch (e) {}

    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_2 with __v_2 */
      __v_2, __getRandomProperty(__v_0,
      /* NumberMutator: Replaced 260219 with 260215 */
      260215), {
        get: function () {
          return new Boolean(true);
        },
        set: function (value) {}
      });
    } catch (e) {}

    try {
      Object.defineProperty(__v_2, __getRandomProperty(__v_0, 260215), {
        get: function () {
          return new Boolean(true);
        },
        set: function (value) {}
      });
    } catch (e) {}
  }
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_1 with __v_0 */

  /* VariableMutator: Replaced __v_3 with __v_1 */
  __v_3[__getRandomProperty(
  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_2,
  /* NumberMutator: Replaced 748320 with 748327 */
  748327)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_3 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_3 */
  __v_3[__getRandomProperty(__v_3,
  /* NumberMutator: Replaced 748320 with 748319 */
  748319)], __callGC();
} catch (e) {}

try {
  __v_3[__getRandomProperty(__v_3, 748319)], __callGC();
} catch (e) {}

/* ExpressionMutator: Cloned sibling */

/* VariableOrObjectMutator: Random mutation */
try {
  /* VariableMutator: Replaced __v_2 with __v_3 */

  /* VariableMutator: Replaced __v_2 with __v_2 */

  /* VariableMutator: Replaced __v_0 with __v_2 */

  /* VariableMutator: Replaced __v_2 with __v_0 */
  __v_3[__getRandomProperty(__v_3,
  /* NumberMutator: Replaced 247153 with 247162 */
  247162)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* FunctionCallMutator: Replaced __f_1 with __f_1 */
  __f_1(
  /* NumberMutator: Replaced 2 with 1 */
  1, __f_0(
  /* VariableMutator: Replaced __v_1 with __v_1 */

  /* VariableMutator: Replaced __v_0 with __v_1 */
  __v_1,
  /* VariableMutator: Replaced __v_2 with __v_3 */

  /* VariableMutator: Replaced __v_1 with __v_2 */
  __v_3));
} catch (e) {}

try {
  __f_1(1, __f_0(__v_1, __v_3));
} catch (e) {}

try {
  __v_3[__getRandomProperty(__v_3, 247162)], __callGC();
} catch (e) {}

/* ExpressionMutator: Cloned sibling */

/* ExpressionMutator: Repeated */
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_0 */
  __f_0(
  /* VariableMutator: Replaced __v_2 with __v_0 */

  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_0,
  /* VariableMutator: Replaced __v_3 with __v_3 */

  /* VariableMutator: Replaced __v_1 with __v_3 */
  __v_3);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_0(
  /* VariableMutator: Replaced __v_2 with __v_2 */
  __v_2,
  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_2);
} catch (e) {}

try {
  __f_0(__v_2, __v_2);
} catch (e) {}

/* ExpressionMutator: Repeated */

/* VariableOrObjectMutator: Random mutation */
try {
  /* VariableMutator: Replaced __v_1 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_1 */
  __v_3 =
  /* VariableMutator: Replaced __v_1 with __v_0 */

  /* VariableMutator: Replaced __v_3 with __v_1 */
  __v_0, __callGC();
} catch (e) {}

try {
  __v_3 = __v_0, __callGC();
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  /* VariableMutator: Replaced __v_0 with __v_0 */
  __v_0[__getRandomProperty(
  /* VariableMutator: Replaced __v_0 with __v_0 */
  __v_0,
  /* NumberMutator: Replaced 159239 with 159227 */
  159227)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* FunctionCallMutator: Deoptimizing __f_1 */
  __f_1(
  /* NumberMutator: Replaced 2 with 10 */
  10,
  /* NumberMutator: Replaced 3 with 7 */
  7);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_1(
  /* NumberMutator: Replaced 2 with -12 */
  -12,
  /* NumberMutator: Replaced 3 with -8 */
  -8);
} catch (e) {}

try {
  __f_1(-12, -8);
} catch (e) {}

try {
  %DeoptimizeFunction(__f_1);
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_2[__getRandomProperty(
  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_2,
  /* NumberMutator: Replaced 159239 with 159223 */
  159223)], __callGC();
} catch (e) {}
