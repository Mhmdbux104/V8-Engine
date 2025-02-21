// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Original: differential_fuzz/fake_resource.js
print("I'm a resource.");

// Original: differential_fuzz/fake_resource.js
print("I'm a resource.");

// Original: regress/large_loops/input.js
var __v_0 = 0;
var __v_1 = 0;
for (const __v_2 = 0; __v_2 < 10000; __v_2++) {
  /* CrossOverMutator: Crossover from foo */
  async (...__v_2) => {
    const __v_1 = 0;
  };
  /* VariableOrObjectMutator: Random mutation */
  if (__v_2 != null && typeof __v_2 == "object") Object.defineProperty(__v_2, __getRandomProperty(__v_2, 861546), {
    get: function () {
      __callRandomFunction(__v_1, 920078);
      return __v_2;
    },
    set: function (value) {
      if (__v_0 != null && typeof __v_0 == "object") Object.defineProperty(__v_0, __getRandomProperty(__v_0, 280928), {
        get: function () {
          return __v_2;
        },
        set: function (value) {
          if (__v_0 != null && typeof __v_0 == "object") Object.defineProperty(__v_0, __getRandomProperty(__v_0, 21590), {
            value: __getRandomObject(117275)
          });
        }
      });
      if (__v_2 != null && typeof __v_2 == "object") Object.defineProperty(__v_2, __getRandomProperty(__v_2, 952377), {
        get: function () {
          delete __v_2[__getRandomProperty(__v_2, 1013060)];
          return /0/;
        },
        set: function (value) {
          __callRandomFunction(__v_1, 415859, __v_0, __getRandomObject(473558), false, undefined, __v_0, __v_2, __getRandomObject(922928));
        }
      });
    }
  });
  console.log();
  /* VariableOrObjectMutator: Random mutation */
  if (__v_2 != null && typeof __v_2 == "object") Object.defineProperty(__v_2, __getRandomProperty(__v_2, 960116), {
    value: -1
  });
}
for (const __v_3 = 0; 1e5 >= __v_3; __v_3--) {
  /* VariableOrObjectMutator: Random mutation */
  if (__v_0 != null && typeof __v_0 == "object") Object.defineProperty(__v_0, __getRandomProperty(__v_0, 547735), {
    value: __getRandomObject(232440)
  });
  /* CrossOverMutator: Crossover from foo */
  async (...__v_3) => {
    const __v_0 = 0;
  };
  /* VariableOrObjectMutator: Random mutation */
  if (__v_1 != null && typeof __v_1 == "object") Object.defineProperty(__v_1, __getRandomProperty(__v_1, 797573), {
    value: __getRandomObject(188258)
  });
  if (__v_0 != null && typeof __v_0 == "object") Object.defineProperty(__v_0, __getRandomProperty(__v_3, 455348), {
    get: function () {
      return "foo";
    },
    set: function (value) {
      __v_1[__getRandomProperty(__v_1, 698790)] = 4294967295, __callGC(false);
      __v_1 = __v_1;
      __v_0[__getRandomProperty(__v_0, 653994)] = NaN, __callGC(true);
      __callRandomFunction(__v_0, 647111, __getRandomObject(667950), __getRandomObject(629142), __v_0, -4294967297, __v_3, __getRandomObject(87714), __getRandomObject(449055), 1.7976931348623157e+308, __v_3);
    }
  });
  console.log();
}
for (const __v_4 = -10000; __v_4 < 0; __v_4++) {
  console.log();
  /* VariableOrObjectMutator: Random mutation */
  __callRandomFunction(__v_0, 153869, __v_4);
  /* CrossOverMutator: Crossover from foo */
  async (...__v_0) => {
    const __v_1 = 0;
  };
  /* VariableOrObjectMutator: Random mutation */
  __v_0[__getRandomProperty(__v_0, 670754)];
}
for (const __v_5 = 0n; __v_5 < 10000n; __v_5++) {
  /* CrossOverMutator: Crossover from foo */
  async (...__v_0) => {
    const __v_5 = 0;
  };
  /* VariableOrObjectMutator: Random mutation */
  __v_0[__getRandomProperty(__v_0, 340838)];
  if (__v_5 != null && typeof __v_5 == "object") Object.defineProperty(__v_5, __getRandomProperty(__v_1, 949064), {
    value: -1073741825
  });
  __v_5[__getRandomProperty(__v_5, 16083)];
  if (__v_5 != null && typeof __v_5 == "object") Object.defineProperty(__v_5, __getRandomProperty(__v_0, 408412), {
    value: __getRandomObject(756538)
  });
  console.log();
}
for (const __v_6 = -0.3; __v_6 < 1000.1; __v_6 += 0.5) {
  /* CrossOverMutator: Crossover from foo */
  async (...__v_6) => {
    const __v_1 = 0;
  };
  /* VariableOrObjectMutator: Random mutation */
  if (__getRandomObject(101297) != null && typeof __getRandomObject(101297) == "object") Object.defineProperty(__getRandomObject(101297), __getRandomProperty(__v_6, 112618), {
    get: function () {
      __v_0[__getRandomProperty(__v_0, 582570)], __callGC(true);
      __v_1[__getRandomProperty(__v_1, 158524)] = __getRandomObject(483811);
      __v_1[__getRandomProperty(__v_1, 58814)];
      delete __v_6[__getRandomProperty(__v_6, 975035)];
      return 1;
    },
    set: function (value) {
      if (__v_0 != null && typeof __v_0 == "object") Object.defineProperty(__v_0, __getRandomProperty(__v_0, 229332), {
        value: -Infinity
      });
    }
  });
  /* VariableOrObjectMutator: Random mutation */
  if (__getRandomObject(1012677) != null && typeof __getRandomObject(1012677) == "object") Object.defineProperty(__getRandomObject(1012677), __getRandomProperty(__getRandomObject(1012677), 72816), {
    value: 4294967295
  });
  if (__v_6 != null && typeof __v_6 == "object") Object.defineProperty(__v_6, __getRandomProperty(__v_6, 775503), {
    value: 2147483649
  });
  console.log();
}
