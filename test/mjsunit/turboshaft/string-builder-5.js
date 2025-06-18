function foo(init) {
  // Initial size is small, then flows into a loop adding a lot ==> will need to
  // resize.
  let str = init.charAt(0) + " am ";
  for (let i = 0; i < 31; i++) {
    str += "constructing a string in a loop".charAt(i);
  }
  return str + "! :)";
}

%PrepareFunctionForOptimization(foo);
assertEquals("I am constructing a string in a loop! :)", foo("I...."));

%OptimizeFunctionOnNextCall(foo);
assertEquals("I am constructing a string in a loop! :)", foo("I...."));
