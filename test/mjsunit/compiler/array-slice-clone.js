// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt

// Test CloneFastJSArray triggered by Array.prototype.slice.
// CloneFastJSArray produces COW arrays.

// Trigger JSCallReducer on slice() and slice(0)
(function() {
  const arr = [1,2,3,4,5];
  const arr2 = [1,2,3,4,5];

  function slicen() {
    return arr.slice();
  }

  function slice0() {
    return arr.slice(0);
  }

  assertEquals(arr.length, slicen().length);
  assertEquals(slicen().length, slice0().length);
  assertEquals(slice0()[2], slicen()[2]);
  %OptimizeFunctionOnNextCall(slice0);
  %OptimizeFunctionOnNextCall(slicen);

  assertEquals(slicen().length, slice0().length);
  // assertOptimized(slicen); assertOptimized(slice0);
})();

// This will cause deopt of sliceDeopt by CheckMap installed by
// JSNativeContextSpecialization::ReduceNamedAccess
(function() {
  const arr = [1,2,3,4,5];

  function sliceDeopt() {
    return arr.slice();
  }

  assertEquals(arr.length, sliceDeopt().length);
  assertEquals(sliceDeopt().length, arr.length);
  %OptimizeFunctionOnNextCall(sliceDeopt);

  sliceDeopt().length;
  // Trigger deopt here
  arr.push(7.2);
  assertEquals(sliceDeopt()[5], 7.2);
})();

// There should not be a deopt cycle.
(function() {
  const arr = [1,2,3,4,5];

  function slicenDeopt() {
    return arr.slice();
  }

  assertEquals(arr.length, slicenDeopt().length);
  assertEquals(slicenDeopt().length, arr.length);
  %OptimizeFunctionOnNextCall(slicenDeopt);

  // Trigger opt
  assertEquals(slicenDeopt().length, arr.length);
  arr.push(7.2);
  // Trigger deopt by CheckMap from JSNativeContextSpecialization
  slicenDeopt().length;

  %OptimizeFunctionOnNextCall(slicenDeopt);
  // Trigger opt again
  slicenDeopt().length;

  // Should not deopt again
  arr.push(8.2);
  slicenDeopt().length;
  // assertOptimized(slicenDeopt);
})();

// JSCallReducer will not reduce since Array'@@species has been changed
(function () {
  let array = [3, 5, 4];

  function sliceSpecies() {
    return array.slice();
  }
  let narr = sliceSpecies();

  assertEquals(narr,array);
  sliceSpecies();

  class MyArray {
    constructor() {
      this[6] = 6;
    }
  };

  array.constructor = [];
  Array[Symbol.species] = MyArray;

  %OptimizeFunctionOnNextCall(sliceSpecies);
  narr = sliceSpecies();
  assertEquals(narr[6], undefined);
})();

// Deopt since Array'@@species has been changed
(function () {
  let array = [3, 5, 4];

  function sliceSpeciesDeopt() {
    return array.slice();
  }
  let narr = sliceSpeciesDeopt();

  assertEquals(narr,array);
  sliceSpeciesDeopt();
  %OptimizeFunctionOnNextCall(sliceSpeciesDeopt);
  narr = sliceSpeciesDeopt();

  // Trigger deopt
  class MyArray {
    constructor() {
      this[6] = 6;
    }
  };

  Array[Symbol.species] = MyArray;
  narr = sliceSpeciesDeopt();
  assertEquals(narr, array);
})();

// JSCallReducer will not reduce because the species has been messed up
(function() {
  const array = [3,4,5];
  class MyArray extends Array {};

  array.constructor = MyArray;
  function sliceConstructor(){
    return array.slice();
  }

  sliceConstructor(); sliceConstructor();

  %OptimizeFunctionOnNextCall(sliceConstructor);
  var narr = sliceConstructor();
  // if optimized, narr will be instanceof Array
  assertTrue(narr instanceof MyArray);
})();

(function() {
  const array = [3,4,5];
  class MyArray extends Array {};

  function sliceConstructorDeopt(){
    return array.slice();
  }

  sliceConstructorDeopt(); sliceConstructorDeopt();

  %OptimizeFunctionOnNextCall(sliceConstructorDeopt);

  var narr = sliceConstructorDeopt();

  array.constructor = MyArray;
  // deopt
  narr = sliceConstructorDeopt();
  // if not deopt, narr will be instanceof Array
  assertTrue(narr instanceof MyArray);
})();

// JSCallReducer adds check for UnreliableReceiverMaps
(function() {
  const arr = [1,2,3,4,5];

  function sliceUnreliable() {
    return arr.slice();
  }
  let narr = sliceUnreliable();

  sliceUnreliable();
  arr["foo"] = 6.2;

  %OptimizeFunctionOnNextCall(sliceUnreliable);
  narr = sliceUnreliable();

  // Trigger deopt because of DependOnStableMaps
  // but not the check installed by ReduceArrayPrototypeSlice itself
  arr["bar"] = 7.2;

  assertEquals(arr, sliceUnreliable());
})();

// Multiple maps
(function() {
  const iarr = [1,2,3];
  const darr = [2.1, 3.3, 0.2];

  function slicems(arr) {
    return arr.slice();
  }

  slicems(iarr); slicems(darr);
  slicems(iarr); slicems(darr);

  %OptimizeFunctionOnNextCall(slicems);
  // The optimization works for both maps
  slicems(iarr); slicems(darr);
  // assertOptimized(slicems);
})();

// Tests for the branch of CanInlineArrayIteratingBuiltin

// JSCallReducer will not reduce to CloneFastJSArray
// if array's prototype is not JS_ARRAY_TYPE
(function () {
  class MyArray extends Array {
    constructor() {
      super();
      this[6]= 6;
    }
  }
  let array = new MyArray(3, 5, 4);

  function sliceProtoNotJSArray() {
    return array.slice();
  }
  let narr = sliceProtoNotJSArray();

  assertEquals(narr,array);
  sliceProtoNotJSArray();
  %OptimizeFunctionOnNextCall(sliceProtoNotJSArray);
  narr = sliceProtoNotJSArray();
  // here, slice supposes to call MyArray's constructor.
  // If we optimize with CloneFastJSArray, Array's constructor is called instead.
  assertEquals(narr[6], 6);
  assertTrue(narr instanceof MyArray);
})();

// JSCallReducer will not reduce to CloneFastJSArray
// if array's instance type is not JS_ARRAY_TYPE.
// CloneFastJSArray does not work with non JS_ARRAY_TYPE.
// Check : receiver_map->instance_type() == JS_ARRAY_TYPE
(function () {
  var x = {"0" : 0, "2": 2} ;
  x.__proto__ = Array.prototype;

  function sliceFakeArray() {
    return x.slice();
  }
  let narr = sliceFakeArray();

  sliceFakeArray();

  %OptimizeFunctionOnNextCall(sliceFakeArray);
  narr = sliceFakeArray();
  assertEquals(narr, []);
})();

// JSCallReducer will not reduce to CloneFastJSArray
// since array is not Fast Elements Kind
// Check : IsFastElementsKind(receiver_map->elements_kind())
(function () {
  var array = [3, 5, 4];

  function sliceNotFast() {
    return array.slice();
  }
  let narr = sliceNotFast();

  assertEquals(narr,array);
  sliceNotFast();

  // a sparse array switches to Dictionary Elements
  array[9999] = 0;
  %DebugPrint(array);
  %OptimizeFunctionOnNextCall(sliceNotFast);
  narr = sliceNotFast();
  assertEquals(narr, array);
})();

(function () {
  var array = [3, 5, 4];

  function sliceNotFastDeopt() {
    return array.slice();
  }
  let narr = sliceNotFastDeopt();

  assertEquals(narr,array);
  sliceNotFastDeopt();

  %OptimizeFunctionOnNextCall(sliceNotFastDeopt);
  narr = sliceNotFastDeopt();

  // a sparse array switches to Dictionary Elements
  array[9999] = 0;
  // trigger deopt because map changes
  narr = sliceNotFastDeopt();
})();

// JSCallReducer will not reduce to CloneFastJSArray
// if array is used as a prototype and has unstable map
(function () {
  var array = [3, 5, 4];

  function sliceProtoMap(arr) {
    return arr.slice();
  }

  // make array's map is_prototype_map()
  var x = {__proto__ : array};

  let narr = sliceProtoMap(array);
  assertEquals(narr,array);
  sliceProtoMap(array);

  // make array's map unstable
  array.push(6.3);
  sliceProtoMap(array);

  %OptimizeFunctionOnNextCall(sliceProtoMap);
  // if optimized, what would happen?
  narr = sliceProtoMap(array);
})();

// JSCallReducer will not reduce to CloneFastJSArray
// if the Array prototype got some elements.
// Check: isolate->IsNoElementsProtectorIntact()
(function () {
  var array = [, 6, 6];

  function sliceProtoElem() {
    return array.slice();
  }
  let narr = sliceProtoElem();

  assertEquals(narr,array);
  sliceProtoElem();

  array.__proto__.push(6);

  %OptimizeFunctionOnNextCall(sliceProtoElem);
  narr = sliceProtoElem();
  // if we optimized, we would get [ , 6, 6]
  // here, slice copies elements from both the object and the prototype
  assertEquals(narr, [6, 6, 6]);
})();

(function () {
  var array = [, 6, 6];

  function sliceProtoElemDeopt() {
    return array.slice();
  }
  let narr = sliceProtoElemDeopt();

  assertEquals(narr,array);
  sliceProtoElemDeopt();

  %OptimizeFunctionOnNextCall(sliceProtoElemDeopt);
  narr = sliceProtoElemDeopt();

  // Deopt
  array.__proto__.push(6);
  narr = sliceProtoElemDeopt();
  assertNotEquals(Object.getOwnPropertyDescriptor(narr, 0), undefined);
  assertEquals(narr[0], 6);
})();

// JSCallReducer will not reduce to CloneFastJSArray
// if the Array prototype is not original
// Check: isolate->IsAnyInitialArrayPrototype(receiver_prototype)
(function () {
  var array = [6, , 6];

  function sliceProtoChanged() {
    return array.slice();
  }
  let narr = sliceProtoChanged();

  assertEquals(narr,array);
  sliceProtoChanged();

  // simply modifying the prototype is not enough
  // we need a new prototype
  array.__proto__ = [ , 6, ];

  %OptimizeFunctionOnNextCall(sliceProtoChanged);
  narr = sliceProtoChanged();
  // if optimized, we would get [6, , 6]
  assertEquals(narr, [6,6,6]);
})();

(function () {
  var array = [6, ,6];

  function sliceProtoChangedDeopt() {
    return array.slice();
  }
  let narr = sliceProtoChangedDeopt();

  assertEquals(narr,array);
  sliceProtoChangedDeopt();

  %OptimizeFunctionOnNextCall(sliceProtoChangedDeopt);
  narr = sliceProtoChangedDeopt();

  // simply modifying the prototype is not enough
  // we need a new prototype
  array.__proto__ = [,6,];
  // deopt because of map changed
  narr = sliceProtoChangedDeopt();

  // if optimized, we would get [6, , 6]
  assertEquals(narr, [6,6,6]);
})();
