function foo(init) {
  let str = init.charAt(0) + " am constructing ";
  for (let i = 0; i < 18; i++) {
    str += "a string in a loop".charAt(i);
  }
  return str + "! :)";
}

%PrepareFunctionForOptimization(foo);
assertEquals("I am constructing a string in a loop! :)", foo("I...."));

%OptimizeFunctionOnNextCall(foo);
assertEquals("I am constructing a string in a loop! :)", foo("I...."));
