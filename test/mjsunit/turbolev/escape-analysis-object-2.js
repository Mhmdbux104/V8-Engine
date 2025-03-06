function baz(deopt) {
  if (deopt) {
    bar.arguments[2].x = 17;
  }
}
%NeverOptimizeFunction(baz);

function bar(o, deopt) {
  o.x = 12;
  baz(deopt);
}

function foo(arg, deopt) {
  let o = { x : arg };
  bar(o, deopt, o); // Calling with 1 extra argument.
  return o.x;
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
