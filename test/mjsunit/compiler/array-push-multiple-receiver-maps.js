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
  testString = testString.replace(new RegExp("deoptArg", 'g'),
    deoptArg ? JSON.stringify(deoptArg) : "undefined");

  //print(testString)
  var modTest = new Function("message", testString);
  //%NeverOptimizeFunction(modTest);
  //print(modTest);
  modTest(message);
}

function test(f, message, ictraining, deoptArg) {
  // Train the call ic to the maps.
  let t = ictraining;
  for (let a of t()) {
    f(a.arr, () => a.el);
  }
  for (let a of t()) {
    f(a.arr, () => a.el);
  }
  %OptimizeFunctionOnNextCall(f);
  message += " trained with" + JSON.stringify(t());
  if (deoptArg == undefined) {
    // Make sure the optimized function can handle
    // all trained maps without deopt.
    for (let a of t()) {
      f(a.arr, () => a.el);
      message += " for args " + JSON.stringify(a);
      assertOptimized(f, undefined, message);
    }
  } else {
    // Trigger deopt, causing no-speculation bit to be set.
    let a1 = deoptArg, a2 = deoptArg;
    message += " for args " + JSON.stringify(a1);
    f(a1.arr, () => a1.el);
    assertUnoptimized(f, undefined, message + " should have been unoptimized");
    %OptimizeFunctionOnNextCall(f);
    // No speculation should protect against further deopts.
    f(a2.arr, () => a2.el);
    assertOptimized(f, undefined,  message + " should have been optimized");
  }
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

function push_reliable(a,g) { let b = g(); a.push(2, b); }
function push_unreliable(a,g) { a.push(2, g()); }

Object.keys(checks).forEach(
  key => {
    let check = checks[key];
    // Run test with reliable map.
    runTest(test, push_reliable, "test-reliable-" + key, check.mkTrainingArguments);
    // Test each deopting arg separately.
    for (let deoptArg of check.deoptingArguments) {
      runTest(test, push_reliable, "testDeopt-reliable-" + key, check.mkTrainingArguments, deoptArg);
    }
    // Run test with unreliable map.
    runTest(test, push_unreliable, "test-unreliable-" + key, check.mkTrainingArguments);
    for (let deoptArg of check.deoptingArguments) {
     runTest(test, push_unreliable, "testDeopt-unreliable-" + key, check.mkTrainingArguments, deoptArg);
    }
  }
);
