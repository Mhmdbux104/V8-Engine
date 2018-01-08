// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt --no-always-opt

function runTest(test, f, message, mkICTraining, deoptArg) {
  var testString = test.toString();
  // Get function body.
  testString = testString.replace(new RegExp("[^\n]*"), "let f = " + f.toString() + ";");
  testString = testString.replace(new RegExp("[^\n]*$"), "");
  // Substitute parameters.
  testString = testString.replace(new RegExp("ictraining", 'g'), mkICTraining.toString());
  if (deoptArg) {
    testString = testString.replace(new RegExp("deoptArg", 'g'), JSON.stringify(deoptArg));
  }
  //print(testString)
  var modTest = new Function("message", testString);
  //%NeverOptimizeFunction(modTest);
  //print(modTest);
  modTest(message);
}

function test(f, message, ictraining) {
  // Train the call ic to the maps.
  let t = ictraining;
  for (let a of t()) {
    f(a.arr, () => a.el);
  }
  for (let a of t()) {
    f(a.arr, () => a.el);
  }
  %OptimizeFunctionOnNextCall(f);
  // Make sure the optimized function can handle
  // all trained maps without deopt.
  for (let a of t()) {
    f(a.arr, () => a.el);
    message += " for args " + JSON.stringify(a);
    assertOptimized(f, undefined, message);
  }
}

function testDeopt(f, message, ictraining, deoptArg) {
  // Train the call ic to the maps.
  let t = ictraining;
  for (let a of t()) {
    f(a.arr, () => a.el);
  }
  for (let a of t()) {
    f(a.arr, () => a.el);
  }
  %OptimizeFunctionOnNextCall(f);

  // Trigger deopt, causing no-speculation bit to be set.
  let a1 = deoptArg, a2 = deoptArg;
  message += " trained with" + JSON.stringify(t()) + " for args " + JSON.stringify(a1);
  f(a1.arr, () => a1.el);
  assertUnoptimized(f, undefined, message + " should have been unoptimized");
  %OptimizeFunctionOnNextCall(f);
  // No speculation should protect against further deopts.
  f(a2.arr, () => a2.el);
  assertOptimized(f, undefined,  message + " should have been optimized");
}

let checks = {
  smiReceiver:
    { mkTrainingArguments : () => [{arr:[1], el:3}],
      deoptingArguments   : [{arr:[1], el:true}, {arr:[0.1], el:1}, {arr:[{}], el:1}]
    },
  objectReceiver:
    { mkTrainingArguments : () => [{arr:[{}], el:0.1}],
      deoptingArguments : []
    },
  multipleSmiReceivers:
    { mkTrainingArguments : () => { let b = [1]; b.x=3; return [{arr:[1], el:3}, {arr:b, el:3}] },
      deoptingArguments : [{arr:[1], el:true}, {arr:[0.1], el:1}, {arr:[{}], el:1}]
    },
  multipleSmiReceiversPackedUnpacked:
    { mkTrainingArguments : () => { let b = [1]; b[100] = 3; return [{arr:[1], el:3}, {arr:b, el:3}] },
      deoptingArguments : [ {arr:[1], el:true} /*, { let b = [0.1]; return {arr:b, el:{}} }, { return {arr:[1], el:{}} } */]
    },
  multipleDoubleReceivers:
    { mkTrainingArguments : () => { let b = [0.1]; b.x=0.3; return [{arr:[0.1], el:0.3}, {arr:b, el:0.3}] },
      deoptingArguments : [{arr:[{}], el:true}, {arr:[0.1], el:true}]
    },
  multipleDoubleReceiversPackedUnpacked:
    { mkTrainingArguments : () => { let b = [0.1]; b[100] = 0.3; return [{arr:[0.1], el:0.3}, {arr:b, el:0.3}] },
      deoptingArguments : [{arr:[{}], el:true}, {arr:[0.1], el:true}]
    },
  multipleMixedReceivers:
    { mkTrainingArguments : () => { let b = [0.1]; b.x=0.3; return [{arr:[1], el:0.3}, {arr:[{}], el:true}, {arr:b, el:0.3}] },
      deoptingArguments : []
    },
  multipleMixedReceiversPackedUnpacked:
    { mkTrainingArguments : () => { let b = [0.1]; b[100] = 0.3; return [{arr:[1], el:0.3}, {arr:[{}], el:true}, {arr:b, el:0.3}] },
      deoptingArguments : []
    },
};

Object.keys(checks).forEach(
  key => {
    let check = checks[key];
    // Run test with reliable map..
    runTest(test, (a, g) => { let b = g(); a.push(2, b); }, "test-reliable-" + key, check.mkTrainingArguments);
    // ..and with unreliable map.
    runTest(test, (a, g) => { a.push(2, g()); }, "test-unreliable-" + key, check.mkTrainingArguments);
  }
);

Object.keys(checks).forEach(
  key => {
    let check = checks[key];
    // Test each depting arg separately.
    for (let deoptArg of check.deoptingArguments) {
      // Run test with reliable map.
      runTest(testDeopt, (a, g) => { let b = g(); a.push(2, b); }, "testDeopt-reliable-" + key, check.mkTrainingArguments, deoptArg);
    }
    for (let deoptArg of check.deoptingArguments) {
      // Run test with unreliable map.
     runTest(testDeopt, (a, g) => { a.push(2, g()); }, "testDeopt-unreliable-" + key, check.mkTrainingArguments, deoptArg);
    }
  }
);
