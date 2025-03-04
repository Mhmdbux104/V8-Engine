function foo(arg, out_obj) {
  let o = { x : arg };
  out_obj.y = o;
  return 42;
}

let o = {};

%PrepareFunctionForOptimization(foo);
foo(42, o);
assertEquals({ y : { x : 42 } }, o);
o = {};

foo(42, o);
assertEquals({ y : { x : 42 } }, o);
o = {};


%OptimizeFunctionOnNextCall(foo);
foo(42, o);
assertEquals({ y : { x : 42 } }, o);
assertOptimized(foo);
