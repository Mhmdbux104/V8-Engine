

function foo(a, b) {
  let c = Math.floor(a) + b;
  console.log(c);
}

let v1 = 0;
let v2 = foo(v1, 0);
v2 = Math.floor(v2);
console.log(v2);

let v3 = 0;
let v4 = foo(v3, 0);
v4 = Math.floor(v4);
console.log(v4);

let v5 = {};
let v6 = {a: v5};
v5.a = 1;
console.log(v6);

