let v1 = 0;
var v2 = 0, v3 = 0;

v4 = 0;
let [v5] = 0;
let {v6} = 0;
let [v7, ...v8] = 2;
let {v9, ...v10} = 2;

function f1() {}

f3 = function f2() {};
(function f3() {
  f3();
})();

f4 = () => 0;

while (none) {
  none;
}

v1;
v2;
v3;
v4;
v5;
v6;
v7;
v8;
v9;
v10;

f1;
f2;
f3;

(v11) => {
  v11;
};

function f5(v12, ...v13) {
  v12;
  v13;
}

v14 = ({v15 = 0, v16 = 0}, v17 = 0) => {
  v15;
  v16;
  v17;
};

class c1 {
  p;
  f() {}
  g(a) {
    a;
    this.f;
    this.p;
    v9 = v8;
    v10 = v9;
  }
}

class c2 extends c1 {}

c4 = class c3 {};

c1;
c2;
c3;
c4;

function f6() {
  v18;
}

let v18 = 0;
f6();

for (const v19 = 0; v19 < v18; v19++) {
  console.log(v19);
}

if (v7) {
  v8 = v7;
  if (v8) {
    v9 = 0;
    v10 = v9;
  } else {
    v10 = 0;
  }
  v8 = v10;
}
console.log(v8);

(function () {
  let v20 = 0;
  if (true) {
    const v21 = {};
    v21.p = v20;
  }
  foo(v20);
})();

(function () {
  let v20 = 0;
  v20 = 0;
  v20 = 0;
  v20 = 0;
  foo(v20);
})();
