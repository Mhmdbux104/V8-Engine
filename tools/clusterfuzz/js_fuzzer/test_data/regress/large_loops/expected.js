// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original: differential_fuzz/fake_resource.js
print("I'm a resource.");

// Original: differential_fuzz/fake_resource.js
print("I'm a resource.");

// Original: regress/large_loops/input.js
try {
  var __v_0 = 0;
} catch (e) {}
try {
  var __v_1 = 0;
} catch (e) {}
try {
  for (const __v_2 = 0; __v_2 < 10000; __v_2++) {
    /* CrossOverMutator: Crossover from foo */
    try {
      async (...__v_1) => {
        const __v_2 = 0;
      };
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __v_0[__getRandomProperty(__v_0, 81149)], __callGC(true);
    } catch (e) {}
    try {
      if (__v_1 != null && typeof __v_1 == "object") try {
        Object.defineProperty(__v_1, __getRandomProperty(__v_1, 602930), {
          value: __v_0
        });
      } catch (e) {}
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      if (__v_0 != null && typeof __v_0 == "object") try {
        Object.defineProperty(__v_0, __getRandomProperty(__v_0, 21590), {
          value: __getRandomObject(117275)
        });
      } catch (e) {}
    } catch (e) {}
    try {
      if (__v_2 != null && typeof __v_2 == "object") try {
        Object.defineProperty(__v_2, __getRandomProperty(__v_2, 952377), {
          get: function () {
            return 1073741823;
          },
          set: function (value) {}
        });
      } catch (e) {}
    } catch (e) {}
    try {
      if (__v_1 != null && typeof __v_1 == "object") try {
        Object.defineProperty(__v_1, __getRandomProperty(__v_1, 260219), {
          get: function () {
            return new Boolean(true);
          },
          set: function (value) {}
        });
      } catch (e) {}
    } catch (e) {}
    try {
      __v_1[__getRandomProperty(__v_1, 748320)];
    } catch (e) {}
    try {
      __callRandomFunction(__v_0, 523045, __v_1, __v_0);
    } catch (e) {}
    try {
      console.log();
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      if (__v_0 != null && typeof __v_0 == "object") try {
        Object.defineProperty(__v_0, __getRandomProperty(__v_0, 343702), {
          get: function () {
            try {
              if (__v_0 != null && typeof __v_0 == "object") try {
                Object.defineProperty(__v_0, __getRandomProperty(__v_0, 1387), {
                  get: function () {
                    try {
                      if (__v_0 != null && typeof __v_0 == "object") try {
                        Object.defineProperty(__v_0, __getRandomProperty(__v_0, 398729), {
                          get: function () {
                            try {
                              __v_1[__getRandomProperty(__v_1, 232440)] = __v_1;
                            } catch (e) {}
                            return __v_0;
                          },
                          set: function (value) {
                            try {
                              if (__v_2 != null && typeof __v_2 == "object") try {
                                Object.defineProperty(__v_2, __getRandomProperty(__v_2, 303842), {
                                  value: __v_1
                                });
                              } catch (e) {}
                            } catch (e) {}
                          }
                        });
                      } catch (e) {}
                    } catch (e) {}
                    return __v_2;
                  },
                  set: function (value) {
                    try {
                      __v_2[__getRandomProperty(__v_2, 315155)], __callGC(true);
                    } catch (e) {}
                  }
                });
              } catch (e) {}
            } catch (e) {}
            return __v_0;
          },
          set: function (value) {
            try {
              __v_1[__getRandomProperty(__v_1, 698790)] = 4294967295, __callGC(false);
            } catch (e) {}
            try {
              __v_1 = __v_1;
            } catch (e) {}
          }
        });
      } catch (e) {}
    } catch (e) {}
    try {
      __v_2[__getRandomProperty(__v_2, 375348)] = false, __callGC(false);
    } catch (e) {}
    try {
      console.log();
    } catch (e) {}
    /* CrossOverMutator: Crossover from foo */
    try {
      async (...__v_2) => {
        const __v_1 = 0;
      };
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __v_0[__getRandomProperty(__v_0, 950547)];
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __v_0[__getRandomProperty(__v_0, 64379)] = -1073741824, __callGC(false);
    } catch (e) {}
    /* CrossOverMutator: Crossover from foo */
    try {
      async (...__v_1) => {
        const __v_0 = 0;
      };
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __v_2[__getRandomProperty(__v_2, 566509)] = null;
    } catch (e) {}
    try {
      __v_2[__getRandomProperty(__v_2, 153869)] = __getRandomObject(509227);
    } catch (e) {}
    try {
      __v_0[__getRandomProperty(__v_0, 750678)] = __getRandomObject(828163);
    } catch (e) {}
    try {
      console.log();
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      if (__v_1 != null && typeof __v_1 == "object") try {
        Object.defineProperty(__v_1, __getRandomProperty(__v_1, 642259), {
          get: function () {
            try {
              delete __v_2[__getRandomProperty(__v_2, 376967)];
            } catch (e) {}
            return __v_1;
          },
          set: function (value) {
            try {
              if (__v_1 != null && typeof __v_1 == "object") try {
                Object.defineProperty(__v_1, __getRandomProperty(__v_0, 31834), {
                  get: function () {
                    return __v_2;
                  },
                  set: function (value) {
                    try {
                      if (__v_2 != null && typeof __v_2 == "object") try {
                        Object.defineProperty(__v_2, __getRandomProperty(__v_2, 915911), {
                          get: function () {
                            return 1073741823;
                          },
                          set: function (value) {}
                        });
                      } catch (e) {}
                    } catch (e) {}
                  }
                });
              } catch (e) {}
            } catch (e) {}
            try {
              delete __v_0[__getRandomProperty(__v_0, 364960)];
            } catch (e) {}
          }
        });
      } catch (e) {}
    } catch (e) {}
    /* CrossOverMutator: Crossover from foo */
    try {
      async (...__v_0) => {
        const __v_2 = 0;
      };
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __v_0[__getRandomProperty(__v_0, 582570)], __callGC(true);
    } catch (e) {}
    try {
      __v_1[__getRandomProperty(__v_1, 158524)] = __getRandomObject(483811);
    } catch (e) {}
    try {
      __v_1[__getRandomProperty(__v_1, 58814)];
    } catch (e) {}
    try {
      delete __v_2[__getRandomProperty(__v_2, 975035)];
    } catch (e) {}
    try {
      if (__v_0 != null && typeof __v_0 == "object") try {
        Object.defineProperty(__v_0, __getRandomProperty(__v_0, 229332), {
          value: -Infinity
        });
      } catch (e) {}
    } catch (e) {}
    try {
      console.log();
    } catch (e) {}
    try {
      console.log();
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __v_1[__getRandomProperty(__v_1, 103919)], __callGC(true);
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __v_0[__getRandomProperty(__v_0, 712353)] = false, __callGC(true);
    } catch (e) {}
    /* CrossOverMutator: Crossover from foo */
    try {
      async (...__v_2) => {
        const __v_0 = 0;
      };
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __v_1 = __v_2, __callGC(true);
    } catch (e) {}
    try {
      console.log();
    } catch (e) {}
    /* CrossOverMutator: Crossover from foo */
    try {
      async (...__v_1) => {
        const __v_2 = 0;
      };
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __callRandomFunction(__v_2, 373151, new String(""));
    } catch (e) {}
    /* CrossOverMutator: Crossover from foo */
    try {
      async (...__v_0) => {
        const __v_1 = 0;
      };
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      if (__v_0 != null && typeof __v_0 == "object") try {
        Object.defineProperty(__v_0, __getRandomProperty(__v_0, 707940), {
          get: function () {
            try {
              __v_0[__getRandomProperty(__v_0, 677184)], __callGC(true);
            } catch (e) {}
            return __v_1;
          },
          set: function (value) {
            try {
              delete __v_0[__getRandomProperty(__v_0, 366463)];
            } catch (e) {}
          }
        });
      } catch (e) {}
    } catch (e) {}
    try {
      console.log();
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __v_1 = __v_0, __callGC(true);
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      delete __v_1[__getRandomProperty(__v_1, 846397)];
    } catch (e) {}
    try {
      if (__v_1 != null && typeof __v_1 == "object") try {
        Object.defineProperty(__v_1, __getRandomProperty(__v_1, 934971), {
          value: Array(0x8000).fill("a")
        });
      } catch (e) {}
    } catch (e) {}
    try {
      if (__v_0 != null && typeof __v_0 == "object") try {
        Object.defineProperty(__v_0, __getRandomProperty(__v_0, 203360), {
          get: function () {
            return __getRandomObject(295642);
          },
          set: function (value) {}
        });
      } catch (e) {}
    } catch (e) {}
    /* CrossOverMutator: Crossover from foo */
    try {
      async (...__v_2) => {
        const __v_0 = 0;
      };
    } catch (e) {}
    try {
      console.log();
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
      __getRandomObject(306617)[__getRandomProperty(__getRandomObject(306617), 462695)] = __v_0;
    } catch (e) {}
  }
} catch (e) {}
