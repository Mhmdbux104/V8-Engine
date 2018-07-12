// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Ensure `Array.prototype.fill` functions correctly for numerous elements
// kinds.

const kTests = { Array: {}};

kTests.Array["PACKED_ELEMENTS"] = {
  Setup() {
    let array = ["Some string", {}, /foobar/, "Another string", {}];
    assertTrue(%HasObjectElements(array));
    assertFalse(%HasHoleyElements(array));
    return array;
  },
  value: "42"
};

kTests.Array["HOLEY_ELEMENTS"] = {
  Setup() {
    let array = ["Some string", , {}, , "Another string"];
    assertTrue(%HasObjectElements(array));
    assertTrue(%HasHoleyElements(array));
    return array;
  },
  value: "42"
};

kTests.Array["PACKED_SMI_ELEMENTS"] = {
  Setup() {
    let array = Array.from([0, -42, 5555, 23, 6]);
    assertTrue(%HasSmiElements(array));
    assertFalse(%HasHoleyElements(array));
    return array;
  },
  value: 42
};

kTests.Array["HOLEY_SMI_ELEMENTS"] = {
  Setup() {
    let array = [0, , 5555, , 6].slice();
    assertTrue(%HasSmiElements(array));
    assertTrue(%HasHoleyElements(array));
    return array;
  },
  value: 42
};

kTests.Array["PACKED_DOUBLE_ELEMENTS"] = {
  Setup() {
    let array = [3.14, 7.00001, NaN, -25.3333, 1.0].slice();
    assertTrue(%HasDoubleElements(array));
    assertFalse(%HasHoleyElements(array));
    return array;
  },
  value: 42.42
};

kTests.Array["HOLEY_DOUBLE_ELEMENTS"] = {
  Setup() {
    let array = [3.14, , , , 1.0].slice();
    assertTrue(%HasDoubleElements(array));
    assertTrue(%HasHoleyElements(array));
    return array;
  },
  value: 42.42
};

kTests.Array["DICTIONARY_ELEMENTS"] = {
  Setup() {
    let array = [0, , 2, 3, 4];
    Object.defineProperty(array, 1, { get() { return this.foo; },
                                      set(val) { this.foo = val; }});
    assertTrue(%HasDictionaryElements(array));
    return array;
  },
  value: "42"
};

// TODO(szuend): Add additional tests receivers other than arrays
//               (Objects, TypedArrays, etc.).

function assertArrayHasValueInRange(obj, value, from, to) {
  for (let i = from; i < to; ++i) {
    assertEquals(value, obj[i]);
  }
}

function RunTest(test, args) {
  let obj = test.Setup();
  assertEquals(5, obj.length);

  Array.prototype.fill.call(obj, args.value, args.from, args.to);
  assertArrayHasValueInRange(obj, args.value, args.from, args.to);
}

function BuildAndRunTest(test) {
  const configurations = [
    {}, {from: 1}, {from: 1, to: 4}
  ];

  let configurationsWithValues = configurations.map((conf) => {
    return {...conf, value: test.value};
  });

  // Add call to 'fill' without any arguments as well (i.e. value is undefined).
  configurationsWithValues = [{}, ...configurationsWithValues];
  configurationsWithValues.forEach(
    (configuration) => RunTest(test, configuration));
}

function RunSuites(suites) {
  Object.keys(suites).forEach(suite => RunSuite(suites[suite]));

  function RunSuite(suite) {
    Object.keys(suite).forEach(test => BuildAndRunTest(suite[test]));
  }
}

RunSuites(kTests);
