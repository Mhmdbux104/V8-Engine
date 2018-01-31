// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
(() => {

benchy('MixedArrayFrom', MixedArrayFrom, MixedArrayFromSetup);
benchy('SmiArrayFrom', SmiArrayFrom, SmiArrayFromSetup);
benchy('SmallSmiArrayFrom', SmallSmiArrayFrom, SmallSmiArrayFromSetup);
benchy('SmiArrayNoMapFrom', SmiArrayNoMapFrom, SmiArrayNoMapFromSetup);
benchy('SmiArrayNoIteratorFrom', SmiArrayNoIteratorFrom, SmiArrayNoIteratorFromSetup);
benchy('TransplantedArrayFrom', TransplantedArrayFrom,
    TransplantedArrayFromSetup);
benchy('DoubleArrayFrom', DoubleArrayFrom, DoubleArrayFromSetup);
benchy('StringArrayFrom', StringArrayFrom, StringArrayFromSetup);
benchy('StringArrayNoMapFrom', StringArrayNoMapFrom, StringArrayNoMapFromSetup);

function ArrayLike() {}
ArrayLike.from = Array.from;

var arg
var result;
var func

function SmallSmiArrayFrom() {
  result = Array.from(arg, func);
}

function SmiArrayNoMapFrom() {
  result = Array.from(arg);
}

function SmiArrayFrom() {
  result = Array.from(arg, func);
}

function SmiArrayNoIteratorFrom() {
  result = Array.from(arg, func);
}

function TransplantedArrayFrom() {
  result = ArrayLike.from(arg, func);
}

function DoubleArrayFrom() {
  result = Array.from(arg, func);
}

function StringArrayFrom() {
  result = Array.from(arg, func);
}

function StringArrayNoMapFrom() {
  result = Array.from(arg);
}

function MixedArrayFrom() {
  result = Array.from(arg, func);
}

function SmallSmiArrayFromSetup() {
  func = (v,i) => v + i;
  arg = [1,2,3];
}

function SmiArrayNoMapFromSetup() {
  arg = [
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
  ];
}

function SmiArrayFromSetup() {
  func = (v,i) => v + i;
  arg = [
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
  ];
}

function SmiArrayNoIteratorFromSetup() {
  func = (v,i) => v + i;
  array = [
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
  ];
  arg = {length: array.length}
  Object.assign(arg, array);
}

function TransplantedArrayFromSetup() {
  func = (v,i) => v + i;
  arg = [
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
  ];
}

function DoubleArrayFromSetup() {
  func = (v,i) => v + i;
  arg = [
      1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5,10.5,
      11.5,12.5,13.5,14.5,15.5,16.5,17.5,18.5,19.5,20.5,
      1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5,10.5,
      11.5,12.5,13.5,14.5,15.5,16.5,17.5,18.5,19.5,20.5,
      1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5,10.5,
      11.5,12.5,13.5,14.5,15.5,16.5,17.5,18.5,19.5,20.5,
      1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5,10.5,
      11.5,12.5,13.5,14.5,15.5,16.5,17.5,18.5,19.5,20.5,
      1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5,10.5,
      11.5,12.5,13.5,14.5,15.5,16.5,17.5,18.5,19.5,20.5,
  ];
}

function StringArrayFromSetup() {
  func = (v,i) => v + i;
  arg = [
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
  ]
}

function StringArrayNoMapFromSetup() {
  func = (v,i) => v + i;
  arg = [
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
  ]
}

function MixedArrayFromSetup() {
  func = (v,i) => v + i;
  arg = [
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,
      1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5,10.5,
      11.5,12.5,13.5,14.5,15.5,16.5,17.5,18.5,19.5,20.5,
      1.5,2.5,3.5,4.5,5.5,6.5,7.5,8.5,9.5,10.5,
      11.5,12.5,13.5,14.5,15.5,16.5,17.5,18.5,19.5,20.5,
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
      "a", "b", "c", "a", "b", "c", "a", "b", "c", "a",
  ]
}

})();
