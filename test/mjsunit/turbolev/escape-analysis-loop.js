function baz(deopt) {
  if (deopt) {
    bar.arguments[0].x += 17;
  }
}
%NeverOptimizeFunction(baz);

function bar(o, n, deopt) {
  for (let i = 0; i < n; i++) {
    o.x += i;
  }
  baz(deopt);
}

function foo(arg, n, deopt) {
  let o = { x : arg };
  bar(o, n, deopt);
  return o.x;
}

%PrepareFunctionForOptimization(bar);
%PrepareFunctionForOptimization(foo);
assertEquals(48, foo(42, 4, false));
assertEquals(87, foo(42, 10, false));

%OptimizeFunctionOnNextCall(foo);
assertEquals(48, foo(42, 4, false));
assertEquals(87, foo(42, 10, false));
assertOptimized(foo);

assertEquals(104, foo(42, 10, true));
assertUnoptimized(foo);
