// Copyright (C) 2024 the V8 project authors. All rights reserved.
// This code is governed by the BSD license found in the LICENSE file.

/*---
description: Test if disposed methods are called in correct async syntax.
includes: [compareArray.js]
features: [explicit-resource-management]
---*/

// Block ----------------
let blockValues = [];

(async function TestUsingInBlock() {
  {
    await using x = {
      value: 1,
      [Symbol.asyncDispose]() {
        blockValues.push(42);
      }
    };
    blockValues.push(43);
  }
})();
assert.compareArray(blockValues, [43, 42]);

// // CaseBlock --------------
// let caseBlockValues = [];

// (async function TestUsingInCaseBlock() {
//   let label = 1;
//   switch (label) {
//     case 1:
//       await using x = {
//         value: 1,
//         [Symbol.asyncDispose]() {
//           caseBlockValues.push(42);
//         }
//       };
//   }
//   caseBlockValues.push(43);
// })();
// assert.compareArray(caseBlockValues, [42, 43]);

// // ForStatement --------------
// let forStatementValues = [];

// (async function TestUsingInForStatement() {
//   for (let i = 0; i < 3; i++) {
//     await using x = {
//       value: i,
//       [Symbol.asyncDispose]() {
//         forStatementValues.push(this.value);
//       }
//     };
//   }
//   forStatementValues.push(3);
// })();
// assert.compareArray(forStatementValues, [0, 1, 2, 3]);

// // ForInStatement --------------
// let forInStatementValues = [];

// (async function TestUsingInForInStatement() {
//   for (let i in [0, 1]) {
//     await using x = {
//       value: i,
//       [Symbol.asyncDispose]() {
//         forInStatementValues.push(this.value);
//       }
//     };
//   }
//   forInStatementValues.push('2');
// })();
// assert.compareArray(forInStatementValues, ['0', '1', '2']);

// // ForOfStatement --------------
// let forOfStatementValues = [];

// (async function TestUsingInForOfStatement() {
//   for (let i of [0, 1]) {
//     await using x = {
//       value: i,
//       [Symbol.asyncDispose]() {
//         forOfStatementValues.push(this.value);
//       }
//     };
//   }
//   forOfStatementValues.push(2);
// })();
// assert.compareArray(forOfStatementValues, [0, 1, 2]);

// // FunctionBody --------------
// let functionBodyValues = [];

// (async function TestUsingInFunctionBody() {
//   await using x = {
//     value: 1,
//     [Symbol.asyncDispose]() {
//       functionBodyValues.push(42);
//     }
//   };
//   await using y = {
//     value: 2,
//     [Symbol.asyncDispose]() {
//       functionBodyValues.push(43);
//     }
//   };
// })();
// assert.compareArray(functionBodyValues, [43, 42]);

// // GeneratorBody --------------
// let generatorBodyValues = [];

// async function* gen() {
//   await using x = {
//     value: 1,
//     [Symbol.asyncDispose]() {
//       generatorBodyValues.push(42);
//     }
//   };
//   yield x;
// }

// (async function TestUsingInGeneratorBody() {
//   let iter = gen();
//   iter.next();
//   iter.next();
//   generatorBodyValues.push(43);
// })();
// assert.compareArray(generatorBodyValues, [42, 43]);

// // ClassStaticBlockBody --------------
// let classStaticBlockBodyValues = [];

// class staticBlockClass {
//   static {
//     await using x = {
//       value: 1,
//       [Symbol.asyncDispose]() {
//         classStaticBlockBodyValues.push(42);
//       }
//     };
//   }
// }

// (function TestUsingInAsyncFunctionBody() {
//   let example = new staticBlockClass();
// })();
// assert.compareArray(classStaticBlockBodyValues, [42]);

// // Lack of dispose method
// let values = [];

// async function TestUsingWithoutDisposeMethod() {
//   {
//     await using x = {value: 1};
//     values.push(43);
//   }
// }
// assert.throws(TypeError, TestUsingWithoutDisposeMethod, 'No dispose method');
