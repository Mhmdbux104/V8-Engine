// Flags: --allow-natives-syntax

function foo() {
  return import.meta;
}

%PrepareFunctionForOptimization(foo);
%OptimizeFunctionOnNextCall(foo);
assertEquals(typeof foo(), 'object');
assertOptimized(foo);
assertEquals(typeof foo(), 'object');
