// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --opt


// Test CloneFastJSArray triggered by JSCallReducer for Array.prototype.slice.
// CloneFastJSArray produces COW arrays if the original array is COW.

// Trigger JSCallReducer on slice() and slice(0)
(function() {
  const arr = [1,2,3,4,5];
  const arr2 = [1,2,3,4,5];

  function slice() {
    return arr.slice();
  }

  function slice0() {
    return arr.slice(0);
  }

  assertEquals(arr, slice());
  assertEquals(slice(), slice0());
  assertEquals(slice0(), slice());

  %OptimizeFunctionOnNextCall(slice0);
  %OptimizeFunctionOnNextCall(slice);

  assertEquals(slice(), slice0());
  // assertOptimized(slice); assertOptimized(slice0);
})();

// This will cause deopt of sliceDeopt by a CheckMap installed by
// JSNativeContextSpecialization::ReduceNamedAccess
(function() {
  const arr = [1,2,3,4,5];

  function sliceDeopt() {
    return arr.slice();
  }

  assertEquals(arr, sliceDeopt());
  assertEquals(sliceDeopt(), arr);

  %OptimizeFunctionOnNextCall(sliceDeopt);
  sliceDeopt();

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

  assertEquals(arr, slicenDeopt());
  assertEquals(slicenDeopt(), arr);

  %OptimizeFunctionOnNextCall(slicenDeopt);
  // Trigger opt
  assertEquals(slicenDeopt(), arr);

  arr.push(7.2);
  // Trigger deopt by CheckMap from JSNativeContextSpecialization
  slicenDeopt();

  %OptimizeFunctionOnNextCall(slicenDeopt);
  // Trigger opt again
  slicenDeopt();

  // Should not deopt again
  arr.push(8.2);
  slicenDeopt();
  // assertOptimized(slicenDeopt);
})();

// JSCallReducer will not reduce since Array'@@species has been changed
(function () {
  let array = [3, 5, 4];

  function sliceSpecies() {
    return array.slice();
  }

  assertEquals(sliceSpecies(), array);
  sliceSpecies();

  class MyArray {};

  Array[Symbol.species] = MyArray;

  %OptimizeFunctionOnNextCall(sliceSpecies);
  let narr = sliceSpecies();
})();

// Deopt since Array'@@species has been changed
(function () {
  let array = [3, 5, 4];

  function sliceSpeciesDeopt() {
    return array.slice();
  }

  assertEquals(sliceSpeciesDeopt(), array);
  sliceSpeciesDeopt();

  %OptimizeFunctionOnNextCall(sliceSpeciesDeopt);
  sliceSpeciesDeopt();

  // Trigger deopt
  class MyArray {};

  Array[Symbol.species] = MyArray;
  assertEquals(sliceSpeciesDeopt(), array);
})();

// JSCallReducer will not reduce because the species has been messed up
(function() {
  const array = [3,4,5];

  function sliceConstructor(){
    return array.slice();
  }

  class MyArray extends Array {};
  array.constructor = MyArray;

  sliceConstructor(); sliceConstructor();

  %OptimizeFunctionOnNextCall(sliceConstructor);
  var narr = sliceConstructor();
  // if optimized, narr will be instanceof Array
  assertTrue(narr instanceof MyArray);
})();

(function() {
  const array = [3,4,5];

  function sliceConstructorDeopt(){
    return array.slice();
  }

  sliceConstructorDeopt(); sliceConstructorDeopt();

  %OptimizeFunctionOnNextCall(sliceConstructorDeopt);

  sliceConstructorDeopt();

  class MyArray extends Array {};
  array.constructor = MyArray;
  // deopt
  var narr = sliceConstructorDeopt();
  // if not deopt, narr will be instanceof Array
  assertTrue(narr instanceof MyArray);
})();

// JSCallReducer adds check for UnreliableReceiverMaps
(function() {
  const arr = [1,2,3,4,5];

  function sliceUnreliable() {
    return arr.slice();
  }

  sliceUnreliable(); sliceUnreliable();
  arr["foo"] = 6.2;

  %OptimizeFunctionOnNextCall(sliceUnreliable);
  // JSCallReducer will add check for UnreliableReceiverMaps
  sliceUnreliable();

  // Trigger deopt because of DependOnStableMaps
  // installed by JSNativeContextSpecialization,
  // but not the check installed by ReduceArrayPrototypeSlice itself
  arr["bar"] = 7.2;

  let narr = sliceUnreliable();
  assertEquals(arr, narr);
  assertEquals(narr["foo"], undefined);
  assertEquals(narr["bar"], undefined);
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

  assertEquals(sliceProtoNotJSArray(),array);
  sliceProtoNotJSArray();

  %OptimizeFunctionOnNextCall(sliceProtoNotJSArray);
  let narr = sliceProtoNotJSArray();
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

  sliceFakeArray(); sliceFakeArray();

  %OptimizeFunctionOnNextCall(sliceFakeArray);
  assertEquals(sliceFakeArray(), []);
})();

// JSCallReducer will not reduce to CloneFastJSArray
// since array is not Fast Elements Kind
// Check : IsFastElementsKind(receiver_map->elements_kind())
(function () {
  var array = [3, 4, 5];

  function sliceNotFast() {
    return array.slice();
  }

  assertEquals(sliceNotFast(),array);
  sliceNotFast();

  // a sparse array switches to Dictionary Elements
  array[9999] = 0;
  %OptimizeFunctionOnNextCall(sliceNotFast);
  var narr = sliceNotFast();
  assertEquals(narr, array);
})();

(function () {
  var array = [3, 4, 5];

  function sliceNotFastDeopt() {
    return array.slice();
  }

  assertEquals(sliceNotFastDeopt(),array);
  sliceNotFastDeopt();

  %OptimizeFunctionOnNextCall(sliceNotFastDeopt);
  sliceNotFastDeopt();

  // a sparse array switches to Dictionary Elements
  array[9999] = 0;
  // trigger deopt because map changes
  assertEquals(sliceNotFastDeopt(),array);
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

  assertEquals(sliceProtoElem(),array);
  sliceProtoElem();

  array.__proto__.push(6);

  %OptimizeFunctionOnNextCall(sliceProtoElem);

  // if we optimized, we would get [ , 6, 6]
  // here, slice copies elements from both the object and the prototype
  let narr = sliceProtoElem();
  assertNotEquals(Object.getOwnPropertyDescriptor(narr,0), undefined);
  assertEquals(narr, [6, 6, 6]);
})();

(function () {
  var array = [, 6, 6];

  function sliceProtoElemDeopt() {
    return array.slice();
  }

  assertEquals(sliceProtoElemDeopt(),array);
  sliceProtoElemDeopt();

  %OptimizeFunctionOnNextCall(sliceProtoElemDeopt);
  sliceProtoElemDeopt();

  // Deopt
  array.__proto__.push(6);
  let narr = sliceProtoElemDeopt();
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

  assertEquals(sliceProtoChanged(),array);
  sliceProtoChanged();

  // change the prototype
  array.__proto__ = [ , 6, ];

  %OptimizeFunctionOnNextCall(sliceProtoChanged);
  let narr = sliceProtoChanged();
  // if optimized, we would get [6, , 6]
  assertNotEquals(Object.getOwnPropertyDescriptor(narr, 1), undefined);
  assertEquals(narr, [6,6,6]);
})();

(function () {
  var array = [6, ,6];

  function sliceProtoChangedDeopt() {
    return array.slice();
  }

  assertEquals(sliceProtoChangedDeopt(),array);
  sliceProtoChangedDeopt();

  %OptimizeFunctionOnNextCall(sliceProtoChangedDeopt);
  sliceProtoChangedDeopt();

  // change the prototype
  array.__proto__ = [,6,];
  // deopt because of map changed
  let narr = sliceProtoChangedDeopt();

  // if optimized, we would get [6, , 6]
  assertNotEquals(Object.getOwnPropertyDescriptor(narr, 1), undefined);
  assertEquals(narr, [6,6,6]);
})();
