// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-set-methods

function assertResultSet(set, expectedResults, expectedType = Set) {
  assertEquals(expectedType, set.constructor);
  let index = 0;
  for (item of set) {
    assertEquals(expectedResults[index], item);
    ++index;
  }
  assertEquals(expectedResults.length, index);
}

const union = Set.prototype.union;
const intersection = Set.prototype.intersection;
const difference = Set.prototype.difference;
const symmetricDifference = Set.prototype.symmetricDifference;
const isSubsetOf = Set.prototype.isSubsetOf;
const isSupersetOf = Set.prototype.isSupersetOf;
const isDisjointFrom = Set.prototype.isDisjointFrom;

function test(method, expectedResult, ...args) {
  const result = method.call(...args);
  assertResultSet(result, expectedResult);
}

function testType(method, expectedResult, expectedType, ...args) {
  const result = method.call(...args);
  assertResultSet(result, expectedResult, expectedType);
}

function testThrows(method, error, ...args) {
  assertThrows(() => method.call(...args), error);
}

const noCtorArray = ["a", 4.3];
noCtorArray.constructor = undefined;

class SetSubclass extends Set {

}

class CustomSet {
  constructor(arg) {
    this.data = [];
    if (arg) {
      for (item of arg) {
        this.data.push(item);
      }
    }
  }
  add(item) {
    this.data.push(item);
  }
  has(item) {
    return this.data.indexOf(item) >= 0;
  }
  [Symbol.iterator]() {
    return this.data[Symbol.iterator]();
  }
  static get [Symbol.species]() {
    return CustomSet;
  }
}

class HundredIterator {
  constructor() {
    this.num = 0;
    this.returnCalled = 0;
  }
  next() {
    ++this.num;
    return this.num > 100 ? {done: true} : {value: this.num};
  }
  return() {
    ++this.returnCalled;
  }
}

class CustomError {

}

class ThrowOnAdd extends Set {
  has() {
    return true;
  }
  add() {
    throw new CustomError();
  }
}

class ThrowOnHas extends Set {
  has() {
    throw new CustomError();
  }
}

class ThrowOnDelete extends Set {
  delete() {
    throw new CustomError();
  }
}

class MakeThrowOnAdd extends Set {
  static get [Symbol.species]() {
    return ThrowOnAdd;
  }
}

function testAbortIteration(method, ctor) {
  const iterator = new HundredIterator();
  const iterable = { [Symbol.iterator]: () => iterator };
  testThrows(method, CustomError, new ctor(), iterable);
  assertEquals(1, iterator.returnCalled);
}

function testBasicTypeErrors(method) {
  testThrows(method, TypeError, [1,2], [3,4]);
  testThrows(method, TypeError, new Set(), 4);
  testThrows(method, TypeError, {}, []);
}

const obj = {};
const arr = [];

test(union, [1,2,3,4], new Set([1,2]), [3,4]);
test(union, [1,4,3,2], new Set([1,4]), new Set([3,2]));
test(union, ["a", 4.3, 55], noCtorArray, [55]);
testType(union, [1,4,3,2], SetSubclass, new SetSubclass([1,4]), new Set([3,2]));
testType(union, [1,4,3,2], CustomSet, new CustomSet([1,4]), new Set([3,2]));
testType(union, [5,6], ThrowOnHas, new ThrowOnHas([5]), [6]);
testAbortIteration(union, ThrowOnAdd);
testBasicTypeErrors(union);

test(intersection, [], new Set([1,2]), [3,4]);
test(intersection, [4.5,"a"], new Set([6, "a", 4.5, {}, []]), [77, 4.5, "a", 9]);
testType(intersection, [3], SetSubclass, new SetSubclass([1,3]), new Set([3,2]));
testType(intersection, [2,3], CustomSet, new CustomSet([3,2]), new Set([2,3]));
testAbortIteration(intersection, ThrowOnAdd);
testAbortIteration(intersection, ThrowOnHas);
testBasicTypeErrors(intersection);

test(difference, [1,2], new Set([1,2]), [3,4]);
test(difference, [6, obj, arr], new Set([6, "a", 4.5, obj, arr]), [77, 4.5, "a", 9]);
testType(difference, [5], ThrowOnHas, new ThrowOnHas([3,5]), [3,6]);
testThrows(difference, CustomError, new MakeThrowOnAdd([3]), []);
testAbortIteration(difference, ThrowOnDelete);
testBasicTypeErrors(difference);

test(symmetricDifference, [1,2,3,4], new Set([1,2]), [3,4]);
test(symmetricDifference, [6, obj, arr, 77, 9], new Set([6, "a", 4.5, obj, arr]), [77, 4.5, "a", 9]);
testType(symmetricDifference, [5,6], ThrowOnHas, new ThrowOnHas([3,5]), [3,6]);
testAbortIteration(symmetricDifference, ThrowOnAdd);
testAbortIteration(symmetricDifference, ThrowOnDelete);
testBasicTypeErrors(symmetricDifference);

assertTrue(new Set(["a",3]).isSubsetOf(new Set([4,3,"a"])));
assertTrue(new Set().isSubsetOf(new Set([4,3,"a"])));
assertFalse(new Set(["a"]).isSubsetOf(new Set([4,3])));
assertFalse(new Set(["a",3]).isSubsetOf(new Set([4,3])));
assertTrue(isSubsetOf.call(["a",3], [4,3,"a"]));
assertTrue(isSubsetOf.call([], [4,3,"a"]));
assertFalse(isSubsetOf.call(["a"], [4,3]));
assertFalse(isSubsetOf.call(["a",3], [4,"a"]));
testThrows(isSubsetOf, TypeError, new Set(), 4);
testThrows(isSubsetOf, TypeError, {}, []);
{
  const iterator = new HundredIterator();
  const iterable = { [Symbol.iterator]: () => iterator };
  testThrows(isSubsetOf, CustomError, iterable, new ThrowOnHas());
  assertEquals(1, iterator.returnCalled);
}

assertTrue(new Set([4,3,"a"]).isSupersetOf(["a",3]));
assertTrue(isSupersetOf.call(new CustomSet([4,3,"a"]), new Set()));
assertFalse(new Set([4,3]).isSupersetOf(["a"]));
assertFalse(new SetSubclass([4,3]).isSupersetOf(new Set(["a",3])));
testAbortIteration(isSupersetOf, ThrowOnHas);
testBasicTypeErrors(isSupersetOf);

assertTrue(new Set([4,"b"]).isDisjointFrom(["a",3]));
assertTrue(isDisjointFrom.call(new CustomSet([4,3,"a"]), new Set()));
assertFalse(new Set([4,3]).isDisjointFrom(["a",4]));
assertFalse(new SetSubclass([4,3]).isDisjointFrom(new Set([4,3])));
testAbortIteration(isDisjointFrom, ThrowOnHas);
testBasicTypeErrors(isDisjointFrom);
