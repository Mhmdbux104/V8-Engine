function bar() {}
%NeverOptimizeFunction(bar);

function foo(str) {
  let start = str.charAt(0) + " am constructing a ";
  let mid = start + "string";
  let mid2 = bar(start); // Preventing string builder.
  return mid + "! :)";
}

%PrepareFunctionForOptimization(foo);
assertEquals("I am constructing a string! :)", foo("I...."));

%OptimizeFunctionOnNextCall(foo);
assertEquals("I am constructing a string! :)", foo("I...."));
