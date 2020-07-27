'use strict';

class Class {
  constructor() {
    this.abc = 789;
    this.selfRef = Class;
  }
}

function foo() {
  let a = 123;
  console.log(a);
}

foo();
let a = 456;
console.log(a);
let b = new Class();
console.log(b.abc);
