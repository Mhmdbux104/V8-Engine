function baz(deopt) {
  if (deopt) {
    bar.arguments[0].x += 17;
  }
}
%NeverOptimizeFunction(baz);

function bar(o, c, deopt) {
  if (c) {
    o.x = 12;
  }
  baz(deopt);
}

function foo(arg, c, deopt) {
  let o = { x : arg };
  bar(o, c, deopt);
  return o.x;
}

%PrepareFunctionForOptimization(bar);
%PrepareFunctionForOptimization(foo);
assertEquals(42, foo(42, false, false));
assertEquals(12, foo(42, true, false));

%OptimizeFunctionOnNextCall(foo);
assertEquals(42, foo(42, false, false));
assertEquals(12, foo(42, true, false));
assertOptimized(foo);

assertEquals(29, foo(42, true, true));
assertUnoptimized(foo);
assertEquals(59, foo(42, false, true));
