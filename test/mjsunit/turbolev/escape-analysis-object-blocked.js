// The object will escape ==> we cannot elide it.

function baz(deopt) {
  if (deopt) {
    bar.arguments[0].x = 17;
  }
}
%NeverOptimizeFunction(baz);

function bar(o, deopt) {
  o.x = 12;
  baz(deopt);
}

function foo(arg, deopt) {
  let o = { x : arg };
  bar(o, deopt);
  return o;
}

%PrepareFunctionForOptimization(bar);
%PrepareFunctionForOptimization(foo);
assertEquals({ x : 12 }, foo(42, false));
assertEquals({ x : 12 }, foo(42, false));

%OptimizeFunctionOnNextCall(foo);
assertEquals({ x : 12 }, foo(42, false));
assertOptimized(foo);

// No deopt this time!
assertEquals({ x : 17 }, foo(42, true));
assertOptimized(foo);
