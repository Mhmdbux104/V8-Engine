// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

//Script mutator: using extra mutations
//Script mutator: using shuffled mutators

// Original: mutation_order/input.js
try {
  var __v_0 =
  /* NumberMutator: Replaced 1 with -1 */
  -1;
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_0 */
  __f_0('foo',
  /* VariableMutator: Replaced __v_1 with __v_3 */

  /* VariableMutator: Replaced __v_1 with __v_1 */
  __v_3);
} catch (e) {}

try {
  var __v_1 = 'str';
} catch (e) {}

try {
  var __v_2 = undefined;
} catch (e) {}

try {
  var __v_3 = {
    /* NumberMutator: Replaced 0 with 8 */
    8:
    /* NumberMutator: Replaced 1 with 2 */
    2
  };
} catch (e) {}

function __f_0(__v_4, __v_5) {
  return (
    /* VariableMutator: Replaced __v_3 with __v_0 */

    /* VariableMutator: Replaced __v_4 with __v_3 */
    __v_0 +
    /* VariableMutator: Replaced __v_5 with __v_1 */

    /* VariableMutator: Replaced __v_5 with __v_5 */
    __v_1
  );
}

/* VariableOrObjectMutator: Random mutation */
try {
  if (
  /* VariableMutator: Replaced __v_1 with __v_2 */

  /* VariableMutator: Replaced __v_3 with __v_1 */

  /* VariableMutator: Replaced __v_1 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_1 */
  __v_2 != null && typeof
  /* VariableMutator: Replaced __v_3 with __v_0 */

  /* VariableMutator: Replaced __v_0 with __v_3 */
  __v_0 == "object") {
    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_1 with __v_3 */

      /* VariableMutator: Replaced __v_0 with __v_1 */
      __v_3, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_0 */
      __v_0,
      /* NumberMutator: Replaced 809602 with 809601 */
      809601), {
        get: function () {
          try {
            /* VariableMutator: Replaced __v_1 with __v_2 */

            /* VariableMutator: Replaced __v_1 with __v_1 */

            /* VariableMutator: Replaced __v_1 with __v_1 */
            __v_2[__getRandomProperty(
            /* VariableMutator: Replaced __v_1 with __v_2 */
            __v_2,
            /* NumberMutator: Replaced 226891 with 226879 */
            226879)] = {
              valueOf: function () {
                return (
                  /* NumberMutator: Replaced 0 with 10 */
                  10
                );
              }
            }, __callGC();
          } catch (e) {}

          return __getRandomObject(
          /* NumberMutator: Replaced 862244 with 862233 */
          862233);
        },
        set: function (value) {
          try {
            __callRandomFunction(
            /* VariableMutator: Replaced __v_0 with __v_2 */

            /* VariableMutator: Replaced __v_2 with __v_0 */
            __v_2,
            /* NumberMutator: Replaced 221737 with 221750 */
            221750, new Number(
            /* NumberMutator: Replaced 0 with -9 */
            -9),
            /* VariableMutator: Replaced __v_3 with __v_3 */

            /* VariableMutator: Replaced __v_3 with __v_3 */
            __v_3, __getRandomObject(
            /* NumberMutator: Replaced 264842 with 264832 */
            264832),
            /* VariableMutator: Replaced __v_0 with __v_1 */

            /* VariableMutator: Replaced __v_0 with __v_0 */
            __v_1, __getRandomObject(
            /* NumberMutator: Replaced 766748 with 766741 */
            766741),
            /* NumberMutator: Replaced 2147483649 with 2147483651 */
            2147483651);
          } catch (e) {}

          try {
            /* VariableMutator: Replaced __v_2 with __v_0 */

            /* VariableMutator: Replaced __v_1 with __v_2 */

            /* VariableMutator: Replaced __v_1 with __v_1 */
            __v_0[__getRandomProperty(
            /* VariableMutator: Replaced __v_2 with __v_2 */
            __v_2,
            /* NumberMutator: Replaced 761771 with 761771 */
            761771)], __callGC();
          } catch (e) {}
        }
      });
    } catch (e) {}

    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_1 with __v_3 */
      __v_3, __getRandomProperty(__v_2,
      /* NumberMutator: Replaced 809602 with 809605 */
      809605), {
        get: function () {
          /* ExpressionMutator: Repeated */
          try {
            /* VariableMutator: Replaced __v_1 with __v_2 */
            __v_2[__getRandomProperty(
            /* VariableMutator: Replaced __v_1 with __v_1 */
            __v_1,
            /* NumberMutator: Replaced 226891 with 1073741824 */
            1073741824)] = {
              valueOf: function () {
                return (
                  /* NumberMutator: Replaced 0 with -5 */
                  -5
                );
              }
            }, __callGC();
          } catch (e) {}

          try {
            /* VariableMutator: Replaced __v_2 with __v_1 */

            /* VariableMutator: Replaced __v_1 with __v_2 */
            __v_1[__getRandomProperty(__v_1,
            /* NumberMutator: Replaced 226891 with 226882 */
            226882)] = {
              valueOf: function () {
                return (
                  /* NumberMutator: Replaced 0 with 7 */
                  7
                );
              }
            }, __callGC();
          } catch (e) {}

          return __getRandomObject(
          /* NumberMutator: Replaced 862244 with 861352 */
          861352);
        },
        set: function (value) {
          /* ExpressionMutator: Repeated */
          try {
            __callRandomFunction(
            /* VariableMutator: Replaced __v_0 with __v_0 */
            __v_0,
            /* NumberMutator: Replaced 221737 with 221738 */
            221738, new Number(
            /* NumberMutator: Replaced 0 with -1 */
            -1),
            /* VariableMutator: Replaced __v_3 with __v_0 */
            __v_0, __getRandomObject(
            /* NumberMutator: Replaced 264842 with 264858 */
            264858),
            /* VariableMutator: Replaced __v_0 with __v_0 */
            __v_0, __getRandomObject(
            /* NumberMutator: Replaced 766748 with 766753 */
            766753),
            /* NumberMutator: Replaced 2147483649 with 2147483635 */
            2147483635);
          } catch (e) {}

          try {
            __callRandomFunction(
            /* VariableMutator: Replaced __v_0 with __v_2 */
            __v_2,
            /* NumberMutator: Replaced 221737 with 221742 */
            221742, new Number(
            /* NumberMutator: Replaced 0 with -5 */
            -5),
            /* VariableMutator: Replaced __v_3 with __v_2 */
            __v_2, __getRandomObject(
            /* NumberMutator: Replaced 264842 with 264828 */
            264828),
            /* VariableMutator: Replaced __v_0 with __v_1 */
            __v_1, __getRandomObject(
            /* NumberMutator: Replaced 766748 with 766755 */
            766755),
            /* NumberMutator: Replaced 2147483649 with 2147483644 */
            2147483644);
          } catch (e) {}

          /* ExpressionMutator: Repeated */
          try {
            /* VariableMutator: Replaced __v_2 with __v_0 */
            __v_0[__getRandomProperty(
            /* VariableMutator: Replaced __v_2 with __v_1 */
            __v_1,
            /* NumberMutator: Replaced 761771 with 761776 */
            761776)], __callGC();
          } catch (e) {}

          try {
            /* VariableMutator: Replaced __v_2 with __v_2 */

            /* VariableMutator: Replaced __v_2 with __v_2 */
            __v_2[__getRandomProperty(__v_2,
            /* NumberMutator: Replaced 761771 with 761759 */
            761759)], __callGC();
          } catch (e) {}
        }
      });
    } catch (e) {}

    try {
      Object.defineProperty(__v_3, __getRandomProperty(__v_2, 809605), {
        get: function () {
          try {
            __v_2[__getRandomProperty(__v_1, 1073741824)] = {
              valueOf: function () {
                return -5;
              }
            }, __callGC();
          } catch (e) {}

          /* ExpressionMutator: Repeated */
          try {
            __v_1[__getRandomProperty(__v_1, 226882)] = {
              valueOf: function () {
                return 7;
              }
            }, __callGC();
          } catch (e) {}

          try {
            __v_1[__getRandomProperty(__v_1, 226882)] = {
              valueOf: function () {
                return 7;
              }
            }, __callGC();
          } catch (e) {}

          return __getRandomObject(861352);
        },
        set: function (value) {
          try {
            __callRandomFunction(__v_0, 221738, new Number(-1), __v_0, __getRandomObject(264858), __v_0, __getRandomObject(766753), 2147483635);
          } catch (e) {}

          /* ExpressionMutator: Repeated */
          try {
            __callRandomFunction(__v_2, 221742, new Number(-5), __v_2, __getRandomObject(264828), __v_1, __getRandomObject(766755), 2147483644);
          } catch (e) {}

          try {
            __callRandomFunction(__v_2, 221742, new Number(-5), __v_2, __getRandomObject(264828), __v_1, __getRandomObject(766755), 2147483644);
          } catch (e) {}

          try {
            __v_0[__getRandomProperty(__v_1, 761776)], __callGC();
          } catch (e) {}

          /* ExpressionMutator: Cloned sibling */
          try {
            __v_2[__getRandomProperty(__v_2, 761759)], __callGC();
          } catch (e) {}

          try {
            __v_2[__getRandomProperty(__v_2, 761759)], __callGC();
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
      /* NumberMutator: Replaced 809602 with 809615 */
      809615), {
        get: function () {
          try {
            /* VariableMutator: Replaced __v_1 with __v_2 */
            __v_2[__getRandomProperty(
            /* VariableMutator: Replaced __v_1 with __v_3 */
            __v_3,
            /* NumberMutator: Replaced 226891 with 226902 */
            226902)] = {
              valueOf: function () {
                return (
                  /* NumberMutator: Replaced 0 with 1 */
                  1
                );
              }
            }, __callGC();
          } catch (e) {}

          return __getRandomObject(
          /* NumberMutator: Replaced 862244 with 862241 */
          862241);
        },
        set: function (value) {
          try {
            __callRandomFunction(
            /* VariableMutator: Replaced __v_0 with __v_2 */
            __v_2,
            /* NumberMutator: Replaced 221737 with 221728 */
            221728, new Number(
            /* NumberMutator: Replaced 0 with -10 */
            -10),
            /* VariableMutator: Replaced __v_3 with __v_1 */
            __v_1, __getRandomObject(
            /* NumberMutator: Replaced 264842 with 264835 */
            264835),
            /* VariableMutator: Replaced __v_0 with __v_0 */
            __v_0, __getRandomObject(
            /* NumberMutator: Replaced 766748 with 766744 */
            766744),
            /* NumberMutator: Replaced 2147483649 with 2147483633 */
            2147483633);
          } catch (e) {}

          try {
            /* VariableMutator: Replaced __v_2 with __v_3 */
            __v_3[__getRandomProperty(
            /* VariableMutator: Replaced __v_2 with __v_3 */
            __v_3,
            /* NumberMutator: Replaced 761771 with 761775 */
            761775)], __callGC();
          } catch (e) {}
        }
      });
    } catch (e) {}
  }
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  /* VariableMutator: Replaced __v_2 with __v_1 */

  /* VariableMutator: Replaced __v_2 with __v_2 */

  /* VariableMutator: Replaced __v_0 with __v_2 */

  /* VariableMutator: Replaced __v_3 with __v_0 */
  __v_1[__getRandomProperty(__v_1,
  /* NumberMutator: Replaced 748320 with 748319 */
  748319)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* FunctionCallMutator: Replaced __f_0 with __f_0 */
  __f_0(
  /* VariableMutator: Replaced __v_3 with __v_1 */

  /* VariableMutator: Replaced __v_0 with __v_3 */
  __v_1,
  /* NumberMutator: Replaced 3 with -8 */
  -8);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_0(
  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_2,
  /* NumberMutator: Replaced 3 with -2 */
  -2);
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  %PrepareFunctionForOptimization(__f_1);
} catch (e) {}

try {
  __f_0(__v_2, -2);
} catch (e) {}

function __f_1(__v_6) {
  return (
    /* FunctionCallMutator: Replaced __f_0 with __f_0 */
    __f_0(
    /* VariableMutator: Replaced __v_6 with __v_1 */

    /* VariableMutator: Replaced __v_6 with __v_6 */
    __v_1,
    /* VariableMutator: Replaced __v_1 with __v_3 */

    /* VariableMutator: Replaced __v_6 with __v_1 */
    __v_3)
  );
}

/* ExpressionMutator: Repeated */

/* VariableOrObjectMutator: Random mutation */
try {
  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_2 with __v_0 */

  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_3[__getRandomProperty(
  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_2,
  /* NumberMutator: Replaced 159239 with 159248 */
  159248)], __callGC();
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  /* FunctionCallMutator: Compiling baseline __f_1 */
  %CompileBaseline(__f_1);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_3 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_3 */
  __v_3[__getRandomProperty(__v_3,
  /* NumberMutator: Replaced 159239 with 159232 */
  159232)], __callGC();
} catch (e) {}

try {
  __v_3[__getRandomProperty(__v_3, 159232)], __callGC();
} catch (e) {}

try {
  /* VariableMutator: Replaced __v_3 with __v_0 */

  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_3 with __v_0 */

  /* VariableMutator: Replaced __v_0 with __v_3 */
  __v_0[__getRandomProperty(__v_0,
  /* NumberMutator: Replaced 563500 with 563498 */
  563498)] = __getRandomObject(
  /* NumberMutator: Replaced 915735 with 915670 */
  915670), __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __callRandomFunction(
  /* VariableMutator: Replaced __v_3 with __v_2 */

  /* VariableMutator: Replaced __v_3 with __v_3 */
  __v_2,
  /* NumberMutator: Replaced 1030779 with Infinity */
  Infinity, __getRandomObject(
  /* NumberMutator: Replaced 917628 with 917630 */
  917630),
  /* NumberMutator: Replaced NaN with NaN */
  NaN, new Boolean(true),
  /* VariableMutator: Replaced __v_0 with __v_0 */

  /* VariableMutator: Replaced __v_0 with __v_0 */
  __v_0, __getRandomObject(
  /* NumberMutator: Replaced 360279 with 360285 */
  360285),
  /* NumberMutator: Replaced 1073741823 with 1073741809 */
  1073741809, __getRandomObject(
  /* NumberMutator: Replaced 678601 with 678591 */
  678591));
} catch (e) {}

try {
  __callRandomFunction(__v_2, Infinity, __getRandomObject(917630), NaN, new Boolean(true), __v_0, __getRandomObject(360285), 1073741809, __getRandomObject(678591));
} catch (e) {}

/* ExpressionMutator: Cloned sibling */

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_3 with __v_1 */

  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_3 with __v_0 */
  __v_1[__getRandomProperty(
  /* VariableMutator: Replaced __v_3 with __v_3 */
  __v_3,
  /* NumberMutator: Replaced 446763 with 446756 */
  446756)] =
  /* NumberMutator: Replaced 0 with 14 */
  14, __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_1 with __v_1 */

  /* VariableMutator: Replaced __v_3 with __v_1 */
  __v_1[__getRandomProperty(__v_1,
  /* NumberMutator: Replaced 446763 with 446749 */
  446749)] =
  /* NumberMutator: Replaced 0 with 13 */
  13, __callGC();
} catch (e) {}

try {
  __v_1[__getRandomProperty(__v_1, 446749)] = 13, __callGC();
} catch (e) {}

try {
  if (
  /* VariableMutator: Replaced __v_3 with __v_1 */

  /* VariableMutator: Replaced __v_2 with __v_3 */

  /* VariableMutator: Replaced __v_1 with __v_2 */

  /* VariableMutator: Replaced __v_1 with __v_1 */
  __v_1 != null && typeof
  /* VariableMutator: Replaced __v_3 with __v_2 */

  /* VariableMutator: Replaced __v_1 with __v_3 */
  __v_2 == "object") {
    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_2 with __v_2 */

      /* VariableMutator: Replaced __v_1 with __v_2 */
      __v_2, __getRandomProperty(__v_1,
      /* NumberMutator: Replaced 21590 with 21582 */
      21582), {
        value: __getRandomObject(
        /* NumberMutator: Replaced 117275 with 117259 */
        117259)
      });
    } catch (e) {}

    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(__v_2, __getRandomProperty(__v_1, 21582), {
        value: __getRandomObject(117259)
      });
    } catch (e) {}

    try {
      Object.defineProperty(__v_2, __getRandomProperty(__v_1, 21582), {
        value: __getRandomObject(117259)
      });
    } catch (e) {}
  }
} catch (e) {}

try {
  if (
  /* VariableMutator: Replaced __v_2 with __v_1 */

  /* VariableMutator: Replaced __v_3 with __v_2 */

  /* VariableMutator: Replaced __v_2 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_1 != null && typeof
  /* VariableMutator: Replaced __v_2 with __v_0 */

  /* VariableMutator: Replaced __v_0 with __v_2 */
  __v_0 == "object") {
    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_0 with __v_2 */

      /* VariableMutator: Replaced __v_0 with __v_0 */
      __v_2, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_0 */
      __v_0,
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

    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_0 with __v_3 */
      __v_3, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_2 */
      __v_2,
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

    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_0 with __v_2 */
      __v_2, __getRandomProperty(__v_1,
      /* NumberMutator: Replaced 952377 with 952371 */
      952371), {
        get: function () {
          return (
            /* NumberMutator: Replaced 1073741823 with 1073741810 */
            1073741810
          );
        },
        set: function (value) {}
      });
    } catch (e) {}

    try {
      Object.defineProperty(__v_2, __getRandomProperty(__v_1, 952371), {
        get: function () {
          return 1073741810;
        },
        set: function (value) {}
      });
    } catch (e) {}
  }
} catch (e) {}

try {
  if (
  /* VariableMutator: Replaced __v_1 with __v_2 */

  /* VariableMutator: Replaced __v_3 with __v_1 */

  /* VariableMutator: Replaced __v_2 with __v_3 */

  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_2 != null && typeof
  /* VariableMutator: Replaced __v_3 with __v_2 */

  /* VariableMutator: Replaced __v_3 with __v_3 */
  __v_2 == "object") {
    /* ExpressionMutator: Repeated */
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_1 with __v_0 */

      /* VariableMutator: Replaced __v_3 with __v_1 */
      __v_0, __getRandomProperty(__v_2,
      /* NumberMutator: Replaced 260219 with 260215 */
      260215), {
        get: function () {
          return new Boolean(true);
        },
        set: function (value) {}
      });
    } catch (e) {}

    try {
      Object.defineProperty(__v_0, __getRandomProperty(__v_2, 260215), {
        get: function () {
          return new Boolean(true);
        },
        set: function (value) {}
      });
    } catch (e) {}

    /* ExpressionMutator: Cloned sibling */
    try {
      Object.defineProperty(__v_0, __getRandomProperty(__v_2, 260215), {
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
  /* VariableMutator: Replaced __v_2 with __v_1 */
  __v_1[__getRandomProperty(
  /* VariableMutator: Replaced __v_2 with __v_3 */
  __v_3,
  /* NumberMutator: Replaced 748320 with 748327 */
  748327)], __callGC();
} catch (e) {}

try {
  __v_1[__getRandomProperty(__v_1, 748319)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_0('foo',
  /* VariableMutator: Replaced __v_1 with __v_3 */
  __v_3);
} catch (e) {}

try {
  __f_0('foo', __v_3);
} catch (e) {}

/* ExpressionMutator: Repeated */

/* VariableOrObjectMutator: Random mutation */
try {
  /* VariableMutator: Replaced __v_2 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_2 */

  /* VariableMutator: Replaced __v_2 with __v_0 */
  __v_3[__getRandomProperty(
  /* VariableMutator: Replaced __v_2 with __v_1 */
  __v_1,
  /* NumberMutator: Replaced 247153 with 247152 */
  247152)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_1 with __v_2 */

  /* VariableMutator: Replaced __v_2 with __v_1 */
  __v_2[__getRandomProperty(__v_2,
  /* NumberMutator: Replaced 247153 with 247162 */
  247162)], __callGC();
} catch (e) {}

try {
  __v_2[__getRandomProperty(__v_2, 247162)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  %CompileBaseline(__f_1);
} catch (e) {}

try {
  %CompileBaseline(__f_1);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_1(
  /* NumberMutator: Replaced 2 with -10 */
  -10, __f_0(
  /* VariableMutator: Replaced __v_3 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_3 */
  __v_3,
  /* VariableMutator: Replaced __v_1 with __v_3 */

  /* VariableMutator: Replaced __v_1 with __v_1 */
  __v_3));
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_1(
  /* NumberMutator: Replaced 2 with 10 */
  10, __f_0(
  /* VariableMutator: Replaced __v_3 with __v_1 */
  __v_1,
  /* VariableMutator: Replaced __v_1 with __v_1 */
  __v_1));
} catch (e) {}

try {
  __f_1(10, __f_0(__v_1, __v_1));
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  if (
  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_2 != null && typeof
  /* VariableMutator: Replaced __v_2 with __v_0 */
  __v_0 == "object") {
    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_0 with __v_0 */
      __v_0, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_0 */
      __v_0,
      /* NumberMutator: Replaced 952377 with 952372 */
      952372), {
        get: function () {
          return (
            /* NumberMutator: Replaced 1073741823 with 1073741828 */
            1073741828
          );
        },
        set: function (value) {}
      });
    } catch (e) {}

    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_0 with __v_0 */
      __v_0, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_1 */
      __v_1,
      /* NumberMutator: Replaced 952377 with 952384 */
      952384), {
        get: function () {
          return (
            /* NumberMutator: Replaced 1073741823 with 1073741813 */
            1073741813
          );
        },
        set: function (value) {}
      });
    } catch (e) {}

    try {
      Object.defineProperty(
      /* VariableMutator: Replaced __v_0 with __v_3 */
      __v_3, __getRandomProperty(
      /* VariableMutator: Replaced __v_3 with __v_2 */
      __v_2,
      /* NumberMutator: Replaced 952377 with 952383 */
      952383), {
        get: function () {
          return (
            /* NumberMutator: Replaced 1073741823 with 1073741838 */
            1073741838
          );
        },
        set: function (value) {}
      });
    } catch (e) {}
  }
} catch (e) {}

/* VariableOrObjectMutator: Random mutation */
try {
  /* VariableMutator: Replaced __v_1 with __v_0 */

  /* VariableMutator: Replaced __v_0 with __v_1 */
  __v_0 =
  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_3 with __v_0 */
  __v_3, __callGC();
} catch (e) {}

/* ExpressionMutator: Cloned sibling */
try {
  __v_1[__getRandomProperty(__v_1, 446749)] = 13, __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* FunctionCallMutator: Compiling baseline __f_0 */
  %CompileBaseline(__f_0);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  %CompileBaseline(__f_0);
} catch (e) {}

try {
  %CompileBaseline(__f_0);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_0(
  /* VariableMutator: Replaced __v_3 with __v_3 */

  /* VariableMutator: Replaced __v_0 with __v_3 */
  __v_3,
  /* VariableMutator: Replaced __v_3 with __v_0 */

  /* VariableMutator: Replaced __v_1 with __v_3 */
  __v_0);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_0(
  /* VariableMutator: Replaced __v_3 with __v_0 */
  __v_0,
  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_2);
} catch (e) {}

try {
  __f_0(__v_0, __v_2);
} catch (e) {}

/* ExpressionMutator: Repeated */

/* VariableOrObjectMutator: Random mutation */
try {
  /* VariableMutator: Replaced __v_3 with __v_2 */

  /* VariableMutator: Replaced __v_0 with __v_3 */

  /* VariableMutator: Replaced __v_3 with __v_0 */
  __v_2[__getRandomProperty(
  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_2,
  /* NumberMutator: Replaced 1020049 with 1022104 */
  1022104)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* VariableMutator: Replaced __v_3 with __v_0 */

  /* VariableMutator: Replaced __v_3 with __v_3 */
  __v_0[__getRandomProperty(__v_0,
  /* NumberMutator: Replaced 1020049 with 1020060 */
  1020060)], __callGC();
} catch (e) {}

try {
  __v_0[__getRandomProperty(__v_0, 1020060)], __callGC();
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  %PrepareFunctionForOptimization(__f_1);
} catch (e) {}

try {
  %PrepareFunctionForOptimization(__f_1);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_1(
  /* VariableMutator: Replaced __v_3 with __v_2 */

  /* VariableMutator: Replaced __v_1 with __v_3 */
  __v_2,
  /* NumberMutator: Replaced 3 with -7 */
  -7);
} catch (e) {}

try {
  __f_1(__v_2, -7);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_1(
  /* VariableMutator: Replaced __v_3 with __v_3 */
  __v_3,
  /* NumberMutator: Replaced 3 with 6 */
  6);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_1(
  /* VariableMutator: Replaced __v_3 with __v_1 */
  __v_1,
  /* NumberMutator: Replaced 3 with 8 */
  8);
} catch (e) {}

try {
  __f_1(__v_1, 8);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  %OptimizeFunctionOnNextCall(__f_1);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  %OptimizeFunctionOnNextCall(__f_1);
} catch (e) {}

try {
  %OptimizeFunctionOnNextCall(__f_1);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  /* FunctionCallMutator: Optimizing __f_1 */
  __f_1(
  /* VariableMutator: Replaced __v_3 with __v_2 */
  __v_2,
  /* NumberMutator: Replaced 3 with -13 */
  -13);
} catch (e) {}

/* ExpressionMutator: Repeated */
try {
  __f_1(
  /* VariableMutator: Replaced __v_3 with __v_0 */
  __v_0,
  /* NumberMutator: Replaced 3 with -1062 */
  -1062);
} catch (e) {}

try {
  __f_1(__v_0, -1062);
} catch (e) {}
