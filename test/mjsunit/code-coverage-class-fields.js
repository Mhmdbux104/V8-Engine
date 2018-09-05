// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --no-always-opt --harmony-class-fields
// Files: test/mjsunit/code-coverage-utils.js

%DebugToggleBlockCoverage(true);

TestCoverage(
"class fields",
`class X {                                 // 000
};                                         // 050
`,
  [
    { start: 0, end: 98, count: 1 },
    { start: 0, end: 0, count: 0 },
  ]
);

TestCoverage(
"class fields",
`class X {                                 // 000
  x = function() { }                       // 050
};                                         // 100
`,
  [
    { start: 0, end: 148, count: 1 },
    { start: 0, end: 0, count: 0 },
    { start: 52, end: 69, count: 0 },
  ]
);

TestCoverage(
"class fields",
`class X {                                 // 000
  x = function() { }                       // 050
};                                         // 100
let x = new X();                           // 150
`,
  [
    { start: 0, end: 198, count: 1 },
    { start: 0, end: 0, count: 1 },
    { start: 52, end: 69, count: 1 },
    { start: 55, end: 69, count: 0 }
  ]
);

TestCoverage(
"class fields",
`class X {                                 // 000
  x = function() { }                       // 050
};                                         // 100
let x = new X();                           // 150
x.x();                                     // 200
`,
  [
    { start: 0, end: 248, count: 1 },
    { start: 0, end: 0, count: 1 },
    { start: 52, end: 69, count: 1 },
    { start: 55, end: 69, count: 1 }
  ]
);

TestCoverage(
"class fields",
`class X {                                 // 000
  x = (function() { })()                   // 050
};                                         // 100
let x = new X();                           // 150
`,
  [
    { start: 0, end: 198, count: 1 },
    { start: 0, end: 0, count: 1 },
    { start: 52, end: 73, count: 1 },
    { start: 56, end: 70, count: 1 }
  ]
);

TestCoverage(
"class fields",
`
function f() {};                           // 000
class X {                                  // 050
  [f()] = (function() { })()               // 100
};                                         // 150
let x = new X();                           // 200
`,
  [
    { start: 0, end: 249, count: 1 },
    { start: 0, end: 15, count: 1 },
    { start: 50, end: 50, count: 1 },
    { start: 107, end: 128, count: 1 },
    { start: 111, end: 125, count: 1 }
  ]
);

TestCoverage(
"class fields",
`class X {                                 // 000
  static x = function() { }                // 050
};                                         // 100
`,
  [
    { start: 0, end: 148, count: 1 },
    { start: 0, end: 0, count: 0 },
    { start: 59, end: 76, count: 1 },
    { start: 62, end: 76, count: 0 }
  ]
);

TestCoverage(
"class fields",
`class X {                                 // 000
  static x = function() { }                // 050
};                                         // 100
X.x();                                     // 150
`,
  [
    { start: 0, end: 198, count: 1 },
    { start: 0, end: 0, count: 0 },
    { start: 59, end: 76, count: 1 },
    { start: 62, end: 76, count: 1 }
  ]
);

TestCoverage(
"class fields",
`class X {                                 // 000
  static x = (function() { })()            // 050
};                                         // 100
`,
  [
    { start: 0, end: 148, count: 1 },
    { start: 0, end: 0, count: 0 },
    { start: 59, end: 80, count: 1 },
    { start: 63, end: 77, count: 1 }
  ]
);

TestCoverage(
"class fields",
`
function f() {}                            // 000
class X {                                  // 050
  static [f()] = (function() { })()        // 100
};                                         // 150
`,
  [
    { start: 0, end: 199, count: 1 },
    { start: 0, end: 15, count: 1 },
    { start: 50, end: 50, count: 0 },
    { start: 114, end: 135, count: 1 },
    { start: 118, end: 132, count: 1 }
  ]
);
