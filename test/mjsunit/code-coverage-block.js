// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --no-always-opt --block-coverage

// Test precise code coverage.

function GetCoverage(source) {
  for (var script of %DebugCollectCoverage()) {
    if (script.script.source == source) return script;
  }
  return undefined;
}

function TestCoverage(name, source, expectation) {
  source = source.trim();
  eval(source);
  %CollectGarbage("collect dead objects");
  var covfefe = GetCoverage(source);
  var stringified_result = JSON.stringify(covfefe);
  var stringified_expectation = JSON.stringify(expectation);
  if (stringified_result != stringified_expectation) {
    print(JSON.stringify(covfefe, undefined, 1));
  }
  assertEquals(stringified_expectation, stringified_result, name + " failed");
}

%DebugToggleBlockCoverage(true);

TestCoverage(
"call an IIFE",
`
(function f() {})();
`,
[{"start":0,"end":20,"count":1},{"start":1,"end":16,"count":1}]
);

TestCoverage(
"call locally allocated function",
`let f = () => 1; f();`,
[{"start":0,"end":21,"count":1},{"start":8,"end":15,"count":1}]
);

TestCoverage(
"if statements",
`
function g() {}
function f(x) {
  if (x == 42) {
    if (x == 43) g(); else g();
  }
  if (x == 42) { g(); } else { g(); }
  if (x == 42) g(); else g();
  if (false) g(); else g();
  if (false) g();
  if (true) g(); else g();
  if (true) g();
}
f(42);
f(43);
`,
[{"start":0,"end":258,"count":1},
 {"start":0,"end":15,"count":11},
 {"start":16,"end":244,"count":2},
 {"start":45,"end":83,"count":1},
 {"start":64,"end":69,"count":0},
 {"start":71,"end":79,"count":1},
 {"start":80,"end":83,"count":1},
 {"start":84,"end":97,"count":2},
 {"start":98,"end":107,"count":1},
 {"start":109,"end":121,"count":1},
 {"start":122,"end":135,"count":2},
 {"start":136,"end":141,"count":1},
 {"start":143,"end":151,"count":1},
 {"start":152,"end":163,"count":2},
 {"start":164,"end":169,"count":0},
 {"start":171,"end":179,"count":2},
 {"start":180,"end":191,"count":2},
 {"start":192,"end":197,"count":0},
 {"start":198,"end":208,"count":2},
 {"start":209,"end":214,"count":2},
 {"start":216,"end":224,"count":0},
 {"start":225,"end":235,"count":2},
 {"start":236,"end":241,"count":2},
 {"start":242,"end":244,"count":2}]
);

function nop() {}

TestCoverage(
"if statement (early return)",
`
!function() {
  if (true) {
    nop();
    return;
    nop();
  }
  nop();
}()
`,
[{"start":0,"end":78,"count":1},
 {"start":1,"end":76,"count":1},
 {"start":24,"end":64,"count":1},
 {"start":65,"end":76,"count":0}]
);

TestCoverage(
"for statements",
`
function g() {}
!function() {
  for (var i = 0; i < 12; i++) g();
  for (var i = 0; i < 12; i++) {
    g();
  }
  for (var i = 0; false; i++) g();
  for (var i = 0; true; i++) break;
  for (var i = 0; i < 12; i++) {
    if (i % 3 == 0) g(); else g();
  }
}();
`,
[{"start":0,"end":259,"count":1},
 {"start":0,"end":15,"count":36},
 {"start":17,"end":256,"count":1},
 {"start":59,"end":64,"count":12},
 {"start":65,"end":94,"count":1},
 {"start":95,"end":110,"count":12},
 {"start":111,"end":139,"count":1},
 {"start":140,"end":145,"count":0},
 {"start":174,"end":181,"count":1},
 {"start":182,"end":211,"count":1},
 {"start":212,"end":253,"count":12},
 {"start":234,"end":239,"count":4},
 {"start":241,"end":249,"count":8},
 {"start":250,"end":253,"count":12},
 {"start":254,"end":256,"count":1}]
);

TestCoverage(
"for statements pt. 2",
`
function g() {}
!function() {
  let j = 0;
  for (let i = 0; i < 12; i++) g();
  for (const i = 0; j < 12; j++) g();
  for (j = 0; j < 12; j++) g();
  for (;;) break;
}();
`,
[{"start":0,"end":171,"count":1},
 {"start":0,"end":15,"count":36},
 {"start":17,"end":168,"count":1},
 {"start":72,"end":77,"count":12},
 {"start":78,"end":109,"count":1},
 {"start":110,"end":115,"count":12},
 {"start":116,"end":141,"count":1},
 {"start":142,"end":147,"count":12},
 {"start":148,"end":157,"count":1},
 {"start":158,"end":165,"count":1},
 {"start":166,"end":168,"count":1}]
);

TestCoverage(
"for statement (early return)",
`
!function() {
  for (var i = 0; i < 10; i++) {
    nop();
    continue;
    nop();
  }
  nop();
  for (;;) {
    nop();
    break;
    nop();
  }
  nop();
  for (;;) {
    nop();
    return;
    nop();
  }
  nop();
}()
`,
[{"start":0,"end":218,"count":1},
 {"start":1,"end":216,"count":1},
 {"start":43,"end":85,"count":10},
 {"start":86,"end":104,"count":1},
 {"start":105,"end":144,"count":1},
 {"start":145,"end":163,"count":1},
 {"start":164,"end":204,"count":1},
 {"start":205,"end":216,"count":0}]
);

TestCoverage(
"while and do-while statements",
`
function g() {}
!function() {
  var i;
  i = 0; while (i < 12) i++;
  i = 0; while (i < 12) { g(); i++; }
  i = 0; while (false) g();
  i = 0; while (true) break;

  i = 0; do i++; while (i < 12);
  i = 0; do { g(); i++; } while (i < 12);
  i = 0; do { g(); } while (false);
  i = 0; do { break; } while (true);
}();
`,
[{"start":0,"end":316,"count":1},
 {"start":0,"end":15,"count":25},
 {"start":17,"end":313,"count":1},
 {"start":61,"end":66,"count":12},
 {"start":67,"end":89,"count":1},
 {"start":90,"end":104,"count":12},
 {"start":105,"end":126,"count":1},
 {"start":127,"end":132,"count":0},
 {"start":154,"end":161,"count":1},
 {"start":162,"end":172,"count":1},
 {"start":173,"end":179,"count":12},
 {"start":180,"end":205,"count":1},
 {"start":206,"end":221,"count":12},
 {"start":222,"end":247,"count":1},
 {"start":248,"end":258,"count":1},
 {"start":259,"end":283,"count":1},
 {"start":284,"end":296,"count":1},
 {"start":297,"end":313,"count":1}]
);

TestCoverage(
"while statement (early return)",
`
!function() {
  let i = 0;
  while (i < 10) {
    i++;
    continue;
    nop();
  }
  nop();
  while (true) {
    nop();
    break;
    nop();
  }
  nop();
  while (true) {
    nop();
    return;
    nop();
  }
  nop();
}()
`,
[{"start":0,"end":223,"count":1},
 {"start":1,"end":221,"count":1},
 {"start":42,"end":82,"count":10},
 {"start":83,"end":105,"count":1},
 {"start":106,"end":145,"count":1},
 {"start":146,"end":168,"count":1},
 {"start":169,"end":209,"count":1},
 {"start":210,"end":221,"count":0}]
);

TestCoverage(
"do-while statement (early return)",
`
!function() {
  let i = 0;
  do {
    i++;
    continue;
    nop();
  } while (i < 10);
  nop();
  do {
    nop();
    break;
    nop();
  } while (true);
  nop();
  do {
    nop();
    return;
    nop();
  } while (true);
  nop();
}()
`,
[{"start":0,"end":235,"count":1},
 {"start":1,"end":233,"count":1},
 {"start":29,"end":70,"count":10},
 {"start":71,"end":98,"count":1},
 {"start":99,"end":139,"count":1},
 {"start":140,"end":165,"count":1},
 {"start":166,"end":207,"count":1},
 {"start":208,"end":233,"count":0}]
);

%DebugToggleBlockCoverage(false);
