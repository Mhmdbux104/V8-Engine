function baz(deopt) {
  if (deopt) {
    bar.arguments[0].y.x = 17;
  }
}
%NeverOptimizeFunction(baz);

function bar(o, deopt) {
  o.y.x = 12;
  baz(deopt, o.y); // blocking escape analysis for o1
}

function foo(arg, deopt) {
  let o1 = { x : arg };
  let o2 = { y : o1 };
  bar(o2, deopt);
  return o2.y.x;
}

%PrepareFunctionForOptimization(bar);
%PrepareFunctionForOptimization(foo);
assertEquals(12, foo(42, false));
assertEquals(12, foo(42, false));

%OptimizeFunctionOnNextCall(foo);
assertEquals(12, foo(42, false));
assertOptimized(foo);

assertEquals(17, foo(42, true));
assertUnoptimized(foo);
