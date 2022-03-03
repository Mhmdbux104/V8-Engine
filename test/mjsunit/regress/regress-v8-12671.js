// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// spec: https://tc39.es/ecma262/multipage/ordinary-and-exotic-objects-behaviours.html#sec-functiondeclarationinstantiation
// This regession focus on checking [var declared "arguments" should bind to
// "arguments exotic object" when has_simple_parameters_ is false and
// inner_scope has var declared "arguments"]


// hasParameterExpressions is false, and argumentsObjectNeeded is true
// according to ES#sec-functiondeclarationinstantiation step 27,
// var declared arguments should bind to arguments exotic object
function foo() {
  assertEquals(typeof arguments, 'object');
  var arguments;
}
foo()

// hasParameterExpressions is false, and argumentsObjectNeeded is true
// according to ES#sec-functiondeclarationinstantiation step 28,
// var declared arguments should bind to arguments exotic object
function foo1([_]) {
  assertEquals(typeof arguments, 'object');
  var arguments;
}
foo1([])

// hasParameterExpressions is false, and argumentsObjectNeeded is true
// according to ES#sec-functiondeclarationinstantiation step 28,
// var declared arguments should bind to arguments exotic object
function foo2(..._) {
  assertEquals(typeof arguments, 'object');
  var arguments;
}
foo2()

// hasParameterExpressions is true, and argumentsObjectNeeded is true
// according to ES#sec-functiondeclarationinstantiation step 28,
// var declared arguments should bind to arguments exotic object
function foo3(_ = 0) {
  assertEquals(typeof arguments, 'object');
  var arguments;
}
foo3()

// hasParameterExpressions is true, and argumentsObjectNeeded is true
// according to ES#sec-functiondeclarationinstantiation step 34, should
// throw because access to let declared arguments
function foo4(_ = 0) {
  return typeof arguments;
  let arguments;
}

assertThrows(foo4);

// hasParameterExpressions is false, and argumentsObjectNeeded is false
// according to ES#sec-functiondeclarationinstantiation step 34,
// should throw because access to let declared arguments
function foo5(_) {
  return typeof arguments;
  let arguments;
}

assertThrows(foo5);
