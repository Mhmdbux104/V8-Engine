function foo(init, c) {
  let str = init.charAt(0) + " am constructing ";
  if (c) {
    str += "a string";
  } else {
    str += "another string";
  }
  return str + "! :)";
}

%PrepareFunctionForOptimization(foo);
assertEquals("I am constructing a string! :)", foo("I....", true));
assertEquals("I am constructing another string! :)", foo("I....", false));

%OptimizeFunctionOnNextCall(foo);
assertEquals("I am constructing a string! :)", foo("I....", true));
assertEquals("I am constructing another string! :)", foo("I....", false));
